#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "../include/massif_workload.h"

static void test_demo_profile(void)
{
    massif_tracker_t tracker;
    massif_heap_stats_t stats;
    massif_snapshot_t snapshot;
    massif_context_usage_t context;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_run_demo_profile(&tracker) == MASSIF_STATUS_OK);
    assert(massif_snapshot_count(&tracker) == 6);
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 0);
    assert(stats.current_bytes == 0);
    assert(stats.peak_bytes == 5120);

    assert(massif_get_snapshot(&tracker, 0, &snapshot));
    assert(snapshot.current_bytes == 1024);
    assert(snapshot.context_count == 1);
    assert(massif_get_snapshot_context(&tracker, 0, 0, &context));
    assert(strcmp(context.label, "input") == 0);
    assert(context.current_bytes == 1024);

    assert(massif_get_snapshot(&tracker, 1, &snapshot));
    assert(snapshot.current_bytes == 3072);
    assert(snapshot.lifetime_peak_bytes == 3072);
    assert(snapshot.context_count == 2);

    assert(massif_get_snapshot(&tracker, 2, &snapshot));
    assert(snapshot.current_bytes == 1024);
    assert(snapshot.interval_peak_bytes == 3072);
    assert(snapshot.context_count == 1);
    assert(massif_get_snapshot_context(&tracker, 2, 0, &context));
    assert(strcmp(context.label, "input") == 0);

    assert(massif_get_snapshot(&tracker, 3, &snapshot));
    assert(snapshot.current_bytes == 5120);
    assert(snapshot.lifetime_peak_bytes == 5120);
    assert(snapshot.context_count == 2);

    assert(massif_get_snapshot(&tracker, 4, &snapshot));
    assert(snapshot.current_bytes == 4096);
    assert(snapshot.context_count == 1);
    assert(massif_get_snapshot_context(&tracker, 4, 0, &context));
    assert(strcmp(context.label, "scratch") == 0);

    assert(massif_get_snapshot(&tracker, 5, &snapshot));
    assert(snapshot.current_bytes == 0);
    assert(snapshot.context_count == 0);
    massif_tracker_destroy(&tracker);
}

static void test_demo_requires_empty_tracker(void)
{
    int allocation;
    massif_tracker_t tracker;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, &allocation, 1, "existing") ==
           MASSIF_STATUS_OK);
    assert(massif_run_demo_profile(&tracker) == MASSIF_STATUS_INVALID_STATE);
    assert(massif_track_release(&tracker, &allocation) == MASSIF_STATUS_OK);
    massif_tracker_destroy(&tracker);
    assert(massif_run_demo_profile(NULL) == MASSIF_STATUS_INVALID_ARGUMENT);
}

int main(void)
{
    test_demo_profile();
    test_demo_requires_empty_tracker();
    return EXIT_SUCCESS;
}
