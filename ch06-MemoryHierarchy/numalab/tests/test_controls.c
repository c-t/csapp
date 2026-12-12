#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sched.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../include/numalab.h"

static void test_thread_affinity(const numalab_topology_t *topology)
{
    numalab_affinity_t affinity = NUMALAB_AFFINITY_INITIALIZER;
    numalab_error_t error;
    numalab_status_t status;
    unsigned int cpu_id = 0;
    bool found_cpu = false;
    size_t node_index;

    for (node_index = 0; node_index < topology->node_count; ++node_index) {
        if (topology->nodes[node_index].allowed_cpu_count != 0) {
            cpu_id = topology->nodes[node_index].allowed_cpu_ids[0];
            found_cpu = true;
            break;
        }
    }
    assert(found_cpu);

    status = numalab_affinity_bind_current_thread(UINT_MAX, &affinity, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    assert(affinity.saved_mask == NULL);

    status = numalab_affinity_bind_current_thread(cpu_id, &affinity, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(sched_getcpu() == (int)cpu_id);
    assert(affinity.saved_mask != NULL);

    status = numalab_affinity_bind_current_thread(cpu_id, &affinity, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    status = numalab_affinity_restore_current_thread(&affinity, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(affinity.saved_mask == NULL);
    assert(affinity.saved_mask_size == 0);

    status = numalab_affinity_restore_current_thread(&affinity, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
}

static void test_memory_policy(const numalab_topology_t *topology)
{
    numalab_error_t error;
    numalab_status_t status;
    unsigned int node_id = 0;
    bool found_node = false;
    size_t node_index;
    long page_size = sysconf(_SC_PAGESIZE);
    void *mapping;

    assert(page_size > 0);
    for (node_index = 0; node_index < topology->node_count; ++node_index) {
        const numalab_node_t *node = &topology->nodes[node_index];

        if (node->memory_allowed && node->has_memory_total &&
            node->memory_total_bytes != 0) {
            node_id = node->node_id;
            found_node = true;
            break;
        }
    }
    assert(found_node);
    mapping = mmap(NULL, (size_t)page_size, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(mapping != MAP_FAILED);

    status = numalab_memory_policy_bind_range(mapping, 0, node_id, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_memory_policy_bind_range((char *)mapping + 1,
                                              (size_t)page_size, node_id,
                                              &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    status = numalab_memory_policy_bind_range(mapping, (size_t)page_size,
                                              node_id, &error);
    assert(status == NUMALAB_STATUS_OK ||
           status == NUMALAB_STATUS_SYSTEM_ERROR ||
           status == NUMALAB_STATUS_NOT_SUPPORTED);
    if (status == NUMALAB_STATUS_OK) {
        assert(error.error_code == 0);
    } else {
        assert(error.error_code != 0);
    }

    assert(munmap(mapping, (size_t)page_size) == 0);
}

int main(void)
{
    numalab_topology_t topology = {0};
    numalab_error_t error;
    numalab_status_t status;

    status = numalab_topology_discover(NUMALAB_SYSFS_NODE_DIRECTORY,
                                       NUMALAB_PROC_STATUS_PATH, &topology,
                                       &error);
    assert(status == NUMALAB_STATUS_OK);
    test_thread_affinity(&topology);
    test_memory_policy(&topology);
    numalab_topology_destroy(&topology);
    puts("test_controls: PASS");
    return EXIT_SUCCESS;
}
