#define _GNU_SOURCE

#include "../include/numalab.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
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

static void clear_buffer(numalab_buffer_t *buffer)
{
    *buffer = (numalab_buffer_t){0};
}

static bool buffer_is_empty(const numalab_buffer_t *buffer)
{
    return buffer->address == NULL && buffer->size == 0 &&
           buffer->mapped_size == 0 && buffer->page_size == 0 &&
           buffer->page_count == 0 && buffer->node_id == 0 &&
           !buffer->policy_applied && !buffer->touched &&
           !buffer->placement_verified && !buffer->placement_matches;
}

static bool buffer_has_valid_mapping(const numalab_buffer_t *buffer)
{
    return buffer->address != NULL && buffer->size != 0 &&
           buffer->mapped_size >= buffer->size && buffer->page_size != 0 &&
           buffer->mapped_size % buffer->page_size == 0 &&
           buffer->page_count == buffer->mapped_size / buffer->page_size &&
           ((uintptr_t)buffer->address % buffer->page_size) == 0;
}

numalab_status_t numalab_buffer_allocate(size_t size,
                                         numalab_buffer_t *buffer,
                                         numalab_error_t *error)
{
    size_t page_size;
    size_t mapped_size;
    long system_page_size;
    void *address;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (buffer == NULL || size == 0) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if (size > NUMALAB_MAX_BUFFER_SIZE) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, E2BIG);
    }
    if (!buffer_is_empty(buffer)) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    errno = 0;
    system_page_size = sysconf(_SC_PAGESIZE);
    if (system_page_size <= 0) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error,
                    errno != 0 ? errno : EINVAL);
    }
    page_size = (size_t)system_page_size;
    if (size > SIZE_MAX - (page_size - 1)) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EOVERFLOW);
    }
    mapped_size = ((size + page_size - 1) / page_size) * page_size;
    if (mapped_size > NUMALAB_MAX_BUFFER_SIZE) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, E2BIG);
    }

    address = mmap(NULL, mapped_size, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (address == MAP_FAILED) {
        int error_code = errno;

        return fail(error_code == ENOMEM ? NUMALAB_STATUS_OUT_OF_MEMORY
                                         : NUMALAB_STATUS_SYSTEM_ERROR,
                    error, error_code);
    }

    buffer->address = address;
    buffer->size = size;
    buffer->mapped_size = mapped_size;
    buffer->page_size = page_size;
    buffer->page_count = mapped_size / page_size;
    return NUMALAB_STATUS_OK;
}

numalab_status_t numalab_buffer_bind_node(numalab_buffer_t *buffer,
                                          unsigned int node_id,
                                          numalab_error_t *error)
{
    numalab_status_t status;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (buffer == NULL || !buffer_has_valid_mapping(buffer) ||
        buffer->policy_applied || buffer->touched) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    status = numalab_memory_policy_bind_range(buffer->address,
                                              buffer->mapped_size, node_id,
                                              error);
    if (status != NUMALAB_STATUS_OK) {
        return status;
    }
    buffer->node_id = node_id;
    buffer->policy_applied = true;
    return NUMALAB_STATUS_OK;
}

numalab_status_t numalab_buffer_touch(numalab_buffer_t *buffer,
                                      numalab_error_t *error)
{
    volatile unsigned char *bytes;
    size_t offset;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (buffer == NULL || !buffer_has_valid_mapping(buffer) ||
        !buffer->policy_applied || buffer->touched) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    bytes = buffer->address;
    for (offset = 0; offset < buffer->mapped_size; offset += buffer->page_size) {
        bytes[offset] = 0;
    }
    buffer->touched = true;
    return NUMALAB_STATUS_OK;
}

numalab_status_t numalab_buffer_verify_placement(
    numalab_buffer_t *buffer, numalab_placement_t *placement,
    numalab_error_t *error)
{
    numalab_placement_t observed = {0};
    void **pages;
    int *page_status;
    size_t index;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (buffer == NULL || placement == NULL ||
        !buffer_has_valid_mapping(buffer) || !buffer->policy_applied ||
        !buffer->touched) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    *placement = (numalab_placement_t){0};
    buffer->placement_verified = false;
    buffer->placement_matches = false;
    if (buffer->page_count > SIZE_MAX / sizeof(*pages) ||
        buffer->page_count > SIZE_MAX / sizeof(*page_status)) {
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, EOVERFLOW);
    }
    pages = malloc(buffer->page_count * sizeof(*pages));
    page_status = malloc(buffer->page_count * sizeof(*page_status));
    if (pages == NULL || page_status == NULL) {
        int error_code = errno;

        free(pages);
        free(page_status);
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, error_code);
    }

    for (index = 0; index < buffer->page_count; ++index) {
        pages[index] =
            (unsigned char *)buffer->address + index * buffer->page_size;
        page_status[index] = INT_MIN;
    }

#if defined(SYS_move_pages)
    errno = 0;
    if (syscall(SYS_move_pages, getpid(), (unsigned long)buffer->page_count,
                pages, NULL, page_status, 0) == -1) {
        int error_code = errno;

        free(pages);
        free(page_status);
        return fail(error_code == ENOSYS ? NUMALAB_STATUS_NOT_SUPPORTED
                                         : NUMALAB_STATUS_SYSTEM_ERROR,
                    error, error_code);
    }
#else
    free(pages);
    free(page_status);
    return fail(NUMALAB_STATUS_NOT_SUPPORTED, error, ENOSYS);
#endif

    observed.page_count = buffer->page_count;
    for (index = 0; index < buffer->page_count; ++index) {
        if (page_status[index] < 0) {
            int error_code = page_status[index] == INT_MIN
                                 ? EIO
                                 : -page_status[index];

            free(pages);
            free(page_status);
            return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, error_code);
        }
        if ((unsigned int)page_status[index] == buffer->node_id) {
            ++observed.pages_on_requested_node;
        } else {
            ++observed.pages_on_other_nodes;
        }
    }
    free(pages);
    free(page_status);

    observed.matches_requested_node =
        observed.pages_on_requested_node == observed.page_count;
    *placement = observed;
    buffer->placement_verified = true;
    buffer->placement_matches = observed.matches_requested_node;
    if (!observed.matches_requested_node) {
        return fail(NUMALAB_STATUS_PLACEMENT_MISMATCH, error, EXDEV);
    }
    return NUMALAB_STATUS_OK;
}

numalab_status_t numalab_buffer_destroy(numalab_buffer_t *buffer,
                                        numalab_error_t *error)
{
    if (error != NULL) {
        error->error_code = 0;
    }
    if (buffer == NULL) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if (buffer->address == NULL) {
        if (!buffer_is_empty(buffer)) {
            return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
        }
        return NUMALAB_STATUS_OK;
    }
    if (buffer->mapped_size == 0 || munmap(buffer->address,
                                           buffer->mapped_size) != 0) {
        int error_code = buffer->mapped_size == 0 ? EINVAL : errno;

        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, error_code);
    }
    clear_buffer(buffer);
    return NUMALAB_STATUS_OK;
}
