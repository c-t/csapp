#define _GNU_SOURCE

#include "../include/numalab.h"

#include <errno.h>
#include <limits.h>
#include <linux/mempolicy.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <unistd.h>

static numalab_status_t fail(numalab_status_t status, numalab_error_t *error,
                             int error_code)
{
    if (error != NULL) {
        error->error_code = error_code;
    }
    return status;
}

static numalab_status_t get_current_affinity(cpu_set_t **mask,
                                             size_t *mask_size,
                                             int *cpu_count,
                                             numalab_error_t *error)
{
    int count = CPU_SETSIZE;

    for (;;) {
        size_t size = CPU_ALLOC_SIZE(count);
        cpu_set_t *current = CPU_ALLOC(count);

        if (current == NULL) {
            return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, errno);
        }
        CPU_ZERO_S(size, current);
        errno = 0;
        if (sched_getaffinity(0, size, current) == 0) {
            *mask = current;
            *mask_size = size;
            *cpu_count = count;
            return NUMALAB_STATUS_OK;
        }

        {
            int error_code = errno;

            CPU_FREE(current);
            if (error_code != EINVAL || count > INT_MAX / 2) {
                return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, error_code);
            }
        }
        count *= 2;
    }
}

numalab_status_t numalab_affinity_bind_current_thread(
    unsigned int cpu_id, numalab_affinity_t *affinity,
    numalab_error_t *error)
{
    cpu_set_t *saved_mask = NULL;
    cpu_set_t *target_mask;
    size_t mask_size = 0;
    int cpu_count = 0;
    numalab_status_t status;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (affinity == NULL || affinity->saved_mask != NULL ||
        affinity->saved_mask_size != 0) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    status = get_current_affinity(&saved_mask, &mask_size, &cpu_count, error);
    if (status != NUMALAB_STATUS_OK) {
        return status;
    }
    if (cpu_id >= (unsigned int)cpu_count ||
        !CPU_ISSET_S((int)cpu_id, mask_size, saved_mask)) {
        CPU_FREE(saved_mask);
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    target_mask = CPU_ALLOC(cpu_count);
    if (target_mask == NULL) {
        int error_code = errno;

        CPU_FREE(saved_mask);
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, error_code);
    }
    CPU_ZERO_S(mask_size, target_mask);
    CPU_SET_S((int)cpu_id, mask_size, target_mask);
    errno = 0;
    if (sched_setaffinity(0, mask_size, target_mask) != 0) {
        int error_code = errno;

        CPU_FREE(target_mask);
        CPU_FREE(saved_mask);
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, error_code);
    }

    CPU_FREE(target_mask);
    affinity->saved_mask = saved_mask;
    affinity->saved_mask_size = mask_size;
    return NUMALAB_STATUS_OK;
}

numalab_status_t numalab_affinity_restore_current_thread(
    numalab_affinity_t *affinity, numalab_error_t *error)
{
    cpu_set_t *saved_mask;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (affinity == NULL || affinity->saved_mask == NULL ||
        affinity->saved_mask_size == 0) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    saved_mask = affinity->saved_mask;
    errno = 0;
    if (sched_setaffinity(0, affinity->saved_mask_size, saved_mask) != 0) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
    }

    CPU_FREE(saved_mask);
    affinity->saved_mask = NULL;
    affinity->saved_mask_size = 0;
    return NUMALAB_STATUS_OK;
}

numalab_status_t numalab_memory_policy_bind_range(
    void *address, size_t length, unsigned int node_id,
    numalab_error_t *error)
{
    unsigned long *node_mask;
    size_t maxnode;
    size_t bits_per_word = sizeof(*node_mask) * CHAR_BIT;
    size_t word_count;
    uintptr_t start;
    long page_size;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (address == NULL || length == 0) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if ((size_t)node_id != node_id) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EOVERFLOW);
    }
    maxnode = (size_t)node_id;
    if (maxnode == SIZE_MAX) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EOVERFLOW);
    }
    ++maxnode;
    if (maxnode > SIZE_MAX - (bits_per_word - 1)) {
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, EOVERFLOW);
    }
    word_count = (maxnode + bits_per_word - 1) / bits_per_word;
    if (word_count > SIZE_MAX / sizeof(*node_mask)) {
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, EOVERFLOW);
    }

    errno = 0;
    page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error,
                    errno != 0 ? errno : EINVAL);
    }
    start = (uintptr_t)address;
    if (start % (uintptr_t)page_size != 0 ||
        length > UINTPTR_MAX - start) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    node_mask = calloc(word_count, sizeof(*node_mask));
    if (node_mask == NULL) {
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, errno);
    }
    node_mask[node_id / bits_per_word] |=
        1UL << (node_id % bits_per_word);

#if defined(SYS_mbind)
    errno = 0;
    if (syscall(SYS_mbind, address, length, MPOL_BIND, node_mask,
                (unsigned long)maxnode, 0UL) == -1) {
        int error_code = errno;

        free(node_mask);
        return fail(error_code == ENOSYS ? NUMALAB_STATUS_NOT_SUPPORTED
                                         : NUMALAB_STATUS_SYSTEM_ERROR,
                    error, error_code);
    }
    free(node_mask);
    return NUMALAB_STATUS_OK;
#else
    free(node_mask);
    return fail(NUMALAB_STATUS_NOT_SUPPORTED, error, ENOSYS);
#endif
}
