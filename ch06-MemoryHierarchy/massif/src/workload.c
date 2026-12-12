#include <stdlib.h>

#include "../include/massif_workload.h"

typedef struct {
    void *address;
    bool tracked;
} demo_block_t;

static massif_status_t allocate_and_track(massif_tracker_t *tracker,
                                          demo_block_t *block,
                                          size_t requested_bytes,
                                          const char *context)
{
    massif_status_t status;

    block->address = malloc(requested_bytes);
    if (block->address == NULL) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }
    status = massif_track_allocation(tracker, block->address, requested_bytes,
                                     context);
    if (status != MASSIF_STATUS_OK) {
        free(block->address);
        *block = (demo_block_t){0};
        return status;
    }
    block->tracked = true;
    return MASSIF_STATUS_OK;
}

static massif_status_t release_block(massif_tracker_t *tracker,
                                     demo_block_t *block)
{
    massif_status_t status;

    if (block->address == NULL || !block->tracked) {
        return MASSIF_STATUS_INVALID_STATE;
    }
    status = massif_track_release(tracker, block->address);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }
    block->tracked = false;
    free(block->address);
    *block = (demo_block_t){0};
    return MASSIF_STATUS_OK;
}

static massif_status_t cleanup_blocks(massif_tracker_t *tracker,
                                      demo_block_t *blocks, size_t count)
{
    massif_status_t first_error = MASSIF_STATUS_OK;
    size_t index;

    for (index = 0; index < count; ++index) {
        massif_status_t status = MASSIF_STATUS_OK;

        if (blocks[index].address == NULL) {
            continue;
        }
        if (blocks[index].tracked) {
            status = massif_track_release(tracker, blocks[index].address);
            if (status != MASSIF_STATUS_OK) {
                if (first_error == MASSIF_STATUS_OK) {
                    first_error = status;
                }
                continue;
            }
        }
        free(blocks[index].address);
        blocks[index] = (demo_block_t){0};
    }

    return first_error;
}

static massif_status_t fail_with_cleanup(massif_tracker_t *tracker,
                                         demo_block_t *blocks, size_t count,
                                         massif_status_t error)
{
    massif_status_t cleanup_status = cleanup_blocks(tracker, blocks, count);

    return cleanup_status == MASSIF_STATUS_OK ? error : cleanup_status;
}

static massif_status_t capture_snapshot(massif_tracker_t *tracker)
{
    massif_snapshot_t snapshot;

    return massif_take_snapshot(tracker, &snapshot);
}

massif_status_t massif_run_demo_profile(massif_tracker_t *tracker)
{
    demo_block_t blocks[3] = {0};
    massif_heap_stats_t stats;
    massif_status_t status;

    if (tracker == NULL) {
        return MASSIF_STATUS_INVALID_ARGUMENT;
    }
    if (!massif_get_heap_stats(tracker, &stats) ||
        stats.active_allocations != 0 || stats.current_bytes != 0 ||
        massif_snapshot_count(tracker) != 0) {
        return MASSIF_STATUS_INVALID_STATE;
    }

    status = allocate_and_track(tracker, &blocks[0], 1024, "input");
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }
    status = capture_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }

    status = allocate_and_track(tracker, &blocks[1], 2048, "cache");
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }
    status = capture_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }

    status = release_block(tracker, &blocks[1]);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }
    status = capture_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }

    status = allocate_and_track(tracker, &blocks[2], 4096, "scratch");
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }
    status = capture_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }

    status = release_block(tracker, &blocks[0]);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }
    status = capture_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }

    status = release_block(tracker, &blocks[2]);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }
    status = capture_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return fail_with_cleanup(tracker, blocks, 3, status);
    }

    return MASSIF_STATUS_OK;
}
