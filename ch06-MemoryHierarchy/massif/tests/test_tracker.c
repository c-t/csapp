#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#include "../include/massif.h"

static void test_allocation_lifecycle(void)
{
    int *first = malloc(sizeof(*first));
    int *second = malloc(sizeof(*second));
    int *untracked = malloc(sizeof(*untracked));
    massif_tracker_t tracker;
    massif_heap_stats_t stats;

    assert(first != NULL);
    assert(second != NULL);
    assert(untracked != NULL);
    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, first, 40) == MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, second, 80) == MASSIF_STATUS_OK);
    assert(massif_is_tracked(&tracker, first));
    assert(massif_is_tracked(&tracker, second));
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 2);
    assert(stats.current_bytes == 120);
    assert(stats.peak_bytes == 120);

    assert(massif_track_allocation(&tracker, first, 40) ==
           MASSIF_STATUS_DUPLICATE_ADDRESS);
    assert(massif_track_release(&tracker, untracked) ==
           MASSIF_STATUS_ADDRESS_NOT_TRACKED);
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 2);
    assert(stats.current_bytes == 120);
    assert(stats.peak_bytes == 120);

    assert(massif_track_release(&tracker, first) == MASSIF_STATUS_OK);
    assert(!massif_is_tracked(&tracker, first));
    assert(massif_is_tracked(&tracker, second));
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 1);
    assert(stats.current_bytes == 80);
    assert(stats.peak_bytes == 120);

    assert(massif_track_allocation(&tracker, first, 24) == MASSIF_STATUS_OK);
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 2);
    assert(stats.current_bytes == 104);
    assert(stats.peak_bytes == 120);
    assert(massif_track_release(&tracker, second) == MASSIF_STATUS_OK);
    assert(massif_track_release(&tracker, first) == MASSIF_STATUS_OK);
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 0);
    assert(stats.current_bytes == 0);
    assert(stats.peak_bytes == 120);

    massif_tracker_destroy(&tracker);
    free(first);
    free(second);
    free(untracked);
}

static void test_zero_size_and_growth(void)
{
    int allocations[20];
    massif_tracker_t tracker;
    massif_heap_stats_t stats;
    size_t index;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    for (index = 0; index < sizeof(allocations) / sizeof(allocations[0]);
         ++index) {
        assert(massif_track_allocation(&tracker, &allocations[index],
                                       index == 0 ? 0 : index) ==
               MASSIF_STATUS_OK);
    }
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 20);
    assert(stats.current_bytes == 190);
    assert(stats.peak_bytes == 190);

    for (index = 0; index < sizeof(allocations) / sizeof(allocations[0]);
         ++index) {
        assert(massif_track_release(&tracker, &allocations[index]) ==
               MASSIF_STATUS_OK);
    }
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 0);
    assert(stats.current_bytes == 0);
    assert(stats.peak_bytes == 190);
    massif_tracker_destroy(&tracker);
}

static void test_overflow_is_transactional(void)
{
    int first;
    int second;
    massif_tracker_t tracker;
    massif_heap_stats_t stats;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, &first, SIZE_MAX) ==
           MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, &second, 1) ==
           MASSIF_STATUS_OVERFLOW);
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 1);
    assert(stats.current_bytes == SIZE_MAX);
    assert(stats.peak_bytes == SIZE_MAX);
    assert(massif_track_release(&tracker, &first) == MASSIF_STATUS_OK);
    massif_tracker_destroy(&tracker);
}

static void test_invalid_arguments(void)
{
    int allocation;
    massif_tracker_t tracker;
    massif_heap_stats_t stats;
    massif_snapshot_t snapshot;

    assert(massif_tracker_init(NULL) == MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_track_allocation(NULL, &allocation, 1) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_track_allocation(&tracker, NULL, 1) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_track_release(NULL, &allocation) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_track_release(&tracker, NULL) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(!massif_is_tracked(NULL, &allocation));
    assert(!massif_is_tracked(&tracker, NULL));
    assert(!massif_get_heap_stats(NULL, &stats));
    assert(!massif_get_heap_stats(&tracker, NULL));
    assert(massif_take_snapshot(NULL, &snapshot) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_take_snapshot(&tracker, NULL) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_snapshot_count(NULL) == 0);
    assert(!massif_get_snapshot(NULL, 0, &snapshot));
    assert(!massif_get_snapshot(&tracker, 0, &snapshot));
    assert(massif_status_string(MASSIF_STATUS_OK) != NULL);
    assert(massif_status_string((massif_status_t)-1) != NULL);
    massif_tracker_destroy(&tracker);
}

static void test_snapshots_and_interval_peaks(void)
{
    int first;
    int second;
    int third;
    massif_tracker_t tracker;
    massif_snapshot_t snapshot;
    massif_snapshot_t stored;
    size_t index;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 1);
    assert(snapshot.active_allocations == 0);
    assert(snapshot.current_bytes == 0);
    assert(snapshot.lifetime_peak_bytes == 0);
    assert(snapshot.interval_peak_bytes == 0);

    assert(massif_track_allocation(&tracker, &first, 100) ==
           MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 2);
    assert(snapshot.active_allocations == 1);
    assert(snapshot.current_bytes == 100);
    assert(snapshot.lifetime_peak_bytes == 100);
    assert(snapshot.interval_peak_bytes == 100);

    assert(massif_track_allocation(&tracker, &second, 80) ==
           MASSIF_STATUS_OK);
    assert(massif_track_release(&tracker, &second) == MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 3);
    assert(snapshot.active_allocations == 1);
    assert(snapshot.current_bytes == 100);
    assert(snapshot.lifetime_peak_bytes == 180);
    assert(snapshot.interval_peak_bytes == 180);
    assert(massif_get_snapshot(&tracker, 1, &stored));
    assert(stored.current_bytes == 100);
    assert(stored.lifetime_peak_bytes == 100);
    assert(stored.interval_peak_bytes == 100);

    assert(massif_track_release(&tracker, &first) == MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 4);
    assert(snapshot.active_allocations == 0);
    assert(snapshot.current_bytes == 0);
    assert(snapshot.lifetime_peak_bytes == 180);
    assert(snapshot.interval_peak_bytes == 100);

    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 5);
    assert(snapshot.interval_peak_bytes == 0);

    assert(massif_track_allocation(&tracker, &third, 50) ==
           MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 6);
    assert(snapshot.current_bytes == 50);
    assert(snapshot.lifetime_peak_bytes == 180);
    assert(snapshot.interval_peak_bytes == 50);
    assert(massif_snapshot_count(&tracker) == 6);
    assert(massif_get_snapshot(&tracker, 5, &stored));
    assert(stored.sequence == 6);
    assert(stored.current_bytes == 50);
    assert(!massif_get_snapshot(&tracker, 6, &stored));

    for (index = 0; index < 12; ++index) {
        assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
        assert(snapshot.sequence == 7 + index);
        assert(snapshot.interval_peak_bytes == 50);
    }
    assert(massif_snapshot_count(&tracker) == 18);
    assert(massif_track_release(&tracker, &third) == MASSIF_STATUS_OK);
    massif_tracker_destroy(&tracker);
}

int main(void)
{
    test_allocation_lifecycle();
    test_zero_size_and_growth();
    test_overflow_is_transactional();
    test_invalid_arguments();
    test_snapshots_and_interval_peaks();
    return EXIT_SUCCESS;
}
