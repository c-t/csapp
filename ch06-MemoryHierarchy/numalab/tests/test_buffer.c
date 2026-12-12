#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "../include/numalab.h"

static unsigned int allowed_memory_node(const numalab_topology_t *topology)
{
    size_t index;

    for (index = 0; index < topology->node_count; ++index) {
        const numalab_node_t *node = &topology->nodes[index];

        if (node->memory_allowed && node->has_memory_total &&
            node->memory_total_bytes != 0) {
            return node->node_id;
        }
    }
    assert(0 && "topology has no allowed memory node");
    return 0;
}

static void test_buffer_lifecycle(unsigned int node_id, size_t page_size)
{
    numalab_buffer_t buffer = {0};
    numalab_placement_t placement = {0};
    numalab_error_t error;
    numalab_status_t status;
    size_t requested_size = page_size + 1;

    status = numalab_buffer_allocate(0, &buffer, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_buffer_allocate((size_t)NUMALAB_MAX_BUFFER_SIZE + 1,
                                     &buffer, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    assert(buffer.address == NULL);

    status = numalab_buffer_allocate(requested_size, &buffer, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(buffer.address != NULL);
    assert(buffer.size == requested_size);
    assert(buffer.mapped_size >= buffer.size);
    assert(buffer.mapped_size % buffer.page_size == 0);
    assert(buffer.page_count == buffer.mapped_size / buffer.page_size);

    status = numalab_buffer_touch(&buffer, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_buffer_verify_placement(&buffer, &placement, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    status = numalab_buffer_bind_node(&buffer, node_id, &error);
    if (status != NUMALAB_STATUS_OK) {
        assert(status == NUMALAB_STATUS_SYSTEM_ERROR ||
               status == NUMALAB_STATUS_NOT_SUPPORTED ||
               status == NUMALAB_STATUS_OUT_OF_MEMORY);
        assert(error.error_code != 0);
        printf("buffer policy request unavailable: %s (code %d)\n",
               numalab_status_string(status), error.error_code);
        assert(numalab_buffer_destroy(&buffer, &error) == NUMALAB_STATUS_OK);
        return;
    }

    status = numalab_buffer_bind_node(&buffer, node_id, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_buffer_touch(&buffer, &error);
    assert(status == NUMALAB_STATUS_OK);
    status = numalab_buffer_touch(&buffer, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    status = numalab_buffer_verify_placement(&buffer, &placement, &error);
    if (status == NUMALAB_STATUS_OK) {
        assert(placement.matches_requested_node);
        assert(placement.pages_on_requested_node == placement.page_count);
        assert(placement.pages_on_other_nodes == 0);
    } else if (status == NUMALAB_STATUS_PLACEMENT_MISMATCH) {
        assert(!placement.matches_requested_node);
        assert(placement.pages_on_requested_node +
                   placement.pages_on_other_nodes ==
               placement.page_count);
        assert(error.error_code == EXDEV);
    } else {
        assert(status == NUMALAB_STATUS_SYSTEM_ERROR ||
               status == NUMALAB_STATUS_NOT_SUPPORTED ||
               status == NUMALAB_STATUS_OUT_OF_MEMORY);
        assert(error.error_code != 0);
        printf("page placement query unavailable: %s (code %d)\n",
               numalab_status_string(status), error.error_code);
    }

    assert(numalab_buffer_destroy(&buffer, &error) == NUMALAB_STATUS_OK);
    assert(buffer.address == NULL);
    assert(numalab_buffer_destroy(&buffer, &error) == NUMALAB_STATUS_OK);
}

int main(void)
{
    numalab_topology_t topology = {0};
    numalab_error_t error;
    numalab_status_t status;
    long page_size = sysconf(_SC_PAGESIZE);
    unsigned int node_id;

    assert(page_size > 0);
    status = numalab_topology_discover(NUMALAB_SYSFS_NODE_DIRECTORY,
                                       NUMALAB_PROC_STATUS_PATH, &topology,
                                       &error);
    assert(status == NUMALAB_STATUS_OK);
    node_id = allowed_memory_node(&topology);
    test_buffer_lifecycle(node_id, (size_t)page_size);
    numalab_topology_destroy(&topology);
    puts("test_buffer: PASS");
    return EXIT_SUCCESS;
}
