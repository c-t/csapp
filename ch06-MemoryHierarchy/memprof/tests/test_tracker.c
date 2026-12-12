#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/memprof.h"

static void test_allocation_and_release(void)
{
    int *first = malloc(sizeof(*first));
    int *second = malloc(sizeof(*second));
    memprof_tracker_t tracker;
    memprof_allocation_record_t record;
    memprof_heap_stats_t stats;
    memprof_site_stats_t site_stats;
    memprof_site_stats_t largest_site;
    char site[] = "parser";

    assert(first != NULL);
    assert(second != NULL);
    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, first, 40, site) ==
           MEMPROF_STATUS_OK);
    site[0] = 'X';
    assert(memprof_track_allocation(&tracker, second, 80, "cache") ==
           MEMPROF_STATUS_OK);
    assert(memprof_tracked_count(&tracker) == 2);
    assert(memprof_record_count(&tracker) == 2);
    assert(memprof_get_heap_stats(&tracker, &stats));
    assert(stats.total_allocations == 2);
    assert(stats.total_releases == 0);
    assert(stats.total_bytes_requested == 120);
    assert(stats.total_bytes_released == 0);
    assert(stats.active_allocations == 2);
    assert(stats.active_bytes == 120);
    assert(stats.peak_active_bytes == 120);
    assert(memprof_site_count(&tracker) == 2);
    assert(memprof_get_site_stats(&tracker, 0, &site_stats));
    assert(strcmp(site_stats.site, "parser") == 0);
    assert(site_stats.allocation_count == 1);
    assert(site_stats.active_allocations == 1);
    assert(site_stats.total_bytes_requested == 40);
    assert(site_stats.active_bytes == 40);
    assert(site_stats.released_bytes == 0);
    assert(memprof_get_site_stats(&tracker, 1, &site_stats));
    assert(strcmp(site_stats.site, "cache") == 0);
    assert(site_stats.total_bytes_requested == 80);
    assert(site_stats.active_bytes == 80);
    assert(memprof_get_largest_active_site(&tracker, &largest_site));
    assert(strcmp(largest_site.site, "cache") == 0);
    assert(largest_site.active_bytes == 80);
    assert(memprof_is_tracked(&tracker, first));
    assert(memprof_is_tracked(&tracker, second));
    assert(memprof_get_record(&tracker, 0, &record));
    assert(record.address == (uintptr_t)first);
    assert(record.size == 40);
    assert(strcmp(record.site, "parser") == 0);
    assert(record.sequence == 1);
    assert(record.active);
    assert(memprof_get_record(&tracker, 1, &record));
    assert(record.address == (uintptr_t)second);
    assert(record.size == 80);
    assert(strcmp(record.site, "cache") == 0);
    assert(record.sequence == 2);
    assert(record.active);

    assert(memprof_track_release(&tracker, first) == MEMPROF_STATUS_OK);
    assert(!memprof_is_tracked(&tracker, first));
    assert(memprof_is_tracked(&tracker, second));
    assert(memprof_tracked_count(&tracker) == 1);
    assert(memprof_get_heap_stats(&tracker, &stats));
    assert(stats.total_allocations == 2);
    assert(stats.total_releases == 1);
    assert(stats.total_bytes_requested == 120);
    assert(stats.total_bytes_released == 40);
    assert(stats.active_allocations == 1);
    assert(stats.active_bytes == 80);
    assert(stats.peak_active_bytes == 120);
    assert(memprof_get_site_stats(&tracker, 0, &site_stats));
    assert(site_stats.active_allocations == 0);
    assert(site_stats.active_bytes == 0);
    assert(site_stats.released_bytes == 40);
    assert(memprof_get_largest_active_site(&tracker, &largest_site));
    assert(strcmp(largest_site.site, "cache") == 0);
    assert(memprof_get_record(&tracker, 0, &record));
    assert(!record.active);
    assert(record.address == (uintptr_t)first);
    assert(record.size == 40);
    assert(strcmp(record.site, "parser") == 0);
    assert(memprof_track_release(&tracker, first) ==
           MEMPROF_STATUS_ADDRESS_NOT_TRACKED);

    assert(memprof_track_allocation(&tracker, first, 24, "reused") ==
           MEMPROF_STATUS_OK);
    assert(memprof_tracked_count(&tracker) == 2);
    assert(memprof_record_count(&tracker) == 3);
    assert(memprof_get_heap_stats(&tracker, &stats));
    assert(stats.total_allocations == 3);
    assert(stats.total_releases == 1);
    assert(stats.total_bytes_requested == 144);
    assert(stats.total_bytes_released == 40);
    assert(stats.active_allocations == 2);
    assert(stats.active_bytes == 104);
    assert(stats.peak_active_bytes == 120);
    assert(memprof_site_count(&tracker) == 3);
    assert(memprof_get_site_stats(&tracker, 2, &site_stats));
    assert(strcmp(site_stats.site, "reused") == 0);
    assert(site_stats.allocation_count == 1);
    assert(site_stats.active_bytes == 24);
    assert(memprof_get_record(&tracker, 2, &record));
    assert(record.address == (uintptr_t)first);
    assert(record.size == 24);
    assert(strcmp(record.site, "reused") == 0);
    assert(record.sequence == 3);
    assert(record.active);
    assert(memprof_track_release(&tracker, second) == MEMPROF_STATUS_OK);
    assert(memprof_track_release(&tracker, first) == MEMPROF_STATUS_OK);
    assert(memprof_tracked_count(&tracker) == 0);
    assert(memprof_get_heap_stats(&tracker, &stats));
    assert(stats.total_allocations == 3);
    assert(stats.total_releases == 3);
    assert(stats.total_bytes_requested == 144);
    assert(stats.total_bytes_released == 144);
    assert(stats.active_allocations == 0);
    assert(stats.active_bytes == 0);
    assert(stats.peak_active_bytes == 120);
    assert(memprof_get_site_stats(&tracker, 1, &site_stats));
    assert(site_stats.active_allocations == 0);
    assert(site_stats.active_bytes == 0);
    assert(site_stats.released_bytes == 80);
    assert(memprof_get_site_stats(&tracker, 2, &site_stats));
    assert(site_stats.active_allocations == 0);
    assert(site_stats.active_bytes == 0);
    assert(site_stats.released_bytes == 24);
    assert(!memprof_get_largest_active_site(&tracker, &largest_site));

    memprof_tracker_destroy(&tracker);
    free(first);
    free(second);
}

static void test_invalid_and_duplicate_events(void)
{
    int allocation;
    memprof_tracker_t tracker;
    memprof_heap_stats_t stats;
    memprof_site_stats_t site_stats;
    memprof_leak_summary_t leak_summary;
    memprof_snapshot_t snapshot;

    assert(memprof_tracker_init(NULL) == MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    assert(!memprof_get_heap_stats(NULL, &stats));
    assert(!memprof_get_heap_stats(&tracker, NULL));
    assert(!memprof_get_site_stats(&tracker, 0, NULL));
    assert(!memprof_get_site_stats(&tracker, 0,
                                   &(memprof_site_stats_t){0}));
    assert(!memprof_get_largest_active_site(&tracker, &site_stats));
    assert(!memprof_get_leak_summary(NULL, &leak_summary));
    assert(!memprof_get_leak_summary(&tracker, NULL));
    assert(!memprof_get_leak_record(&tracker, 0, NULL));
    assert(memprof_take_snapshot(NULL, &snapshot) ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_take_snapshot(&tracker, NULL) ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(!memprof_get_snapshot(&tracker, 0, &snapshot));
    assert(!memprof_get_snapshot(&tracker, 0, NULL));
    assert(memprof_track_allocation(NULL, &allocation, 1, "test") ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_track_allocation(&tracker, NULL, 1, "test") ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_track_allocation(&tracker, &allocation, 1, NULL) ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_track_release(&tracker, NULL) ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(!memprof_get_record(&tracker, 0, NULL));
    assert(!memprof_get_record(&tracker, 0, &(memprof_allocation_record_t){0}));
    assert(memprof_track_allocation(&tracker, &allocation, 1, "test") ==
           MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &allocation, 1, "test") ==
           MEMPROF_STATUS_DUPLICATE_ADDRESS);
    assert(memprof_track_release(&tracker, &allocation) == MEMPROF_STATUS_OK);
    assert(memprof_track_release(&tracker, &allocation) ==
           MEMPROF_STATUS_ADDRESS_NOT_TRACKED);
    assert(memprof_site_count(&tracker) == 1);
    assert(memprof_get_site_stats(&tracker, 0, &(memprof_site_stats_t){0}));
    assert(!memprof_get_site_stats(&tracker, 1, &(memprof_site_stats_t){0}));
    memprof_tracker_destroy(&tracker);
}

static void test_tracker_growth(void)
{
    enum { ALLOCATION_COUNT = 17 };
    void *allocations[ALLOCATION_COUNT];
    memprof_tracker_t tracker;
    memprof_site_stats_t site_stats;
    char site[32];
    size_t index;

    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    for (index = 0; index < ALLOCATION_COUNT; ++index) {
        allocations[index] = malloc(1);
        assert(allocations[index] != NULL);
        assert(snprintf(site, sizeof(site), "site-%zu", index) > 0);
        assert(memprof_track_allocation(&tracker, allocations[index],
                                        index + 1, site) ==
               MEMPROF_STATUS_OK);
    }
    assert(memprof_tracked_count(&tracker) == ALLOCATION_COUNT);
    assert(memprof_record_count(&tracker) == ALLOCATION_COUNT);
    assert(memprof_site_count(&tracker) == ALLOCATION_COUNT);
    assert(memprof_get_site_stats(&tracker, 0, &site_stats));
    assert(strcmp(site_stats.site, "site-0") == 0);
    assert(memprof_get_site_stats(&tracker, ALLOCATION_COUNT - 1, &site_stats));
    assert(strcmp(site_stats.site, "site-16") == 0);
    assert(site_stats.allocation_count == 1);
    assert(site_stats.active_bytes == ALLOCATION_COUNT);
    {
        memprof_heap_stats_t stats;

        assert(memprof_get_heap_stats(&tracker, &stats));
        assert(stats.total_allocations == ALLOCATION_COUNT);
        assert(stats.total_bytes_requested == 153);
        assert(stats.active_allocations == ALLOCATION_COUNT);
        assert(stats.active_bytes == 153);
        assert(stats.peak_active_bytes == 153);
    }

    for (index = ALLOCATION_COUNT; index > 0; --index) {
        assert(memprof_track_release(&tracker, allocations[index - 1]) ==
               MEMPROF_STATUS_OK);
        free(allocations[index - 1]);
    }
    assert(memprof_tracked_count(&tracker) == 0);
    assert(memprof_record_count(&tracker) == ALLOCATION_COUNT);
    assert(memprof_site_count(&tracker) == ALLOCATION_COUNT);
    {
        memprof_heap_stats_t stats;

        assert(memprof_get_heap_stats(&tracker, &stats));
        assert(stats.total_releases == ALLOCATION_COUNT);
        assert(stats.total_bytes_released == 153);
        assert(stats.active_allocations == 0);
        assert(stats.active_bytes == 0);
        assert(stats.peak_active_bytes == 153);
    }
    memprof_tracker_destroy(&tracker);
}

static void test_largest_site_tie(void)
{
    int first;
    int second;
    memprof_tracker_t tracker;
    memprof_site_stats_t largest_site;

    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &first, 0, "first") ==
           MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &second, 0, "second") ==
           MEMPROF_STATUS_OK);
    assert(memprof_get_largest_active_site(&tracker, &largest_site));
    assert(strcmp(largest_site.site, "first") == 0);
    assert(memprof_track_release(&tracker, &first) == MEMPROF_STATUS_OK);
    assert(memprof_get_largest_active_site(&tracker, &largest_site));
    assert(strcmp(largest_site.site, "second") == 0);
    assert(memprof_track_release(&tracker, &second) == MEMPROF_STATUS_OK);
    assert(!memprof_get_largest_active_site(&tracker, &largest_site));
    memprof_tracker_destroy(&tracker);
}

static void test_leak_detection(void)
{
    int released;
    int outstanding;
    int zero_size;
    memprof_tracker_t tracker;
    memprof_leak_summary_t summary;
    memprof_allocation_record_t record;

    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &released, 64, "temporary") ==
           MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &outstanding, 128, "buffer") ==
           MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &zero_size, 0, "empty") ==
           MEMPROF_STATUS_OK);
    assert(memprof_track_release(&tracker, &released) == MEMPROF_STATUS_OK);

    assert(memprof_get_leak_summary(&tracker, &summary));
    assert(summary.outstanding_allocations == 2);
    assert(summary.outstanding_bytes == 128);
    assert(memprof_get_leak_record(&tracker, 0, &record));
    assert(record.address == (uintptr_t)&outstanding);
    assert(record.size == 128);
    assert(strcmp(record.site, "buffer") == 0);
    assert(record.active);
    assert(memprof_get_leak_record(&tracker, 1, &record));
    assert(record.address == (uintptr_t)&zero_size);
    assert(record.size == 0);
    assert(strcmp(record.site, "empty") == 0);
    assert(record.active);
    assert(!memprof_get_leak_record(&tracker, 2, &record));

    assert(memprof_track_release(&tracker, &outstanding) == MEMPROF_STATUS_OK);
    assert(memprof_track_release(&tracker, &zero_size) == MEMPROF_STATUS_OK);
    assert(memprof_get_leak_summary(&tracker, &summary));
    assert(summary.outstanding_allocations == 0);
    assert(summary.outstanding_bytes == 0);
    assert(!memprof_get_leak_record(&tracker, 0, &record));
    memprof_tracker_destroy(&tracker);
}

static void test_snapshots(void)
{
    int first;
    int second;
    memprof_tracker_t tracker;
    memprof_snapshot_t snapshot;
    size_t index;

    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &first, 100, "first") ==
           MEMPROF_STATUS_OK);
    assert(memprof_take_snapshot(&tracker, &snapshot) == MEMPROF_STATUS_OK);
    assert(snapshot.sequence == 1);
    assert(snapshot.stats.total_allocations == 1);
    assert(snapshot.stats.active_allocations == 1);
    assert(snapshot.stats.active_bytes == 100);
    assert(snapshot.stats.peak_active_bytes == 100);
    assert(snapshot.allocations_since_previous == 1);
    assert(snapshot.bytes_requested_since_previous == 100);
    assert(snapshot.interval_peak_active_bytes == 100);

    assert(memprof_track_release(&tracker, &first) == MEMPROF_STATUS_OK);
    assert(memprof_take_snapshot(&tracker, &snapshot) == MEMPROF_STATUS_OK);
    assert(snapshot.sequence == 2);
    assert(snapshot.stats.active_allocations == 0);
    assert(snapshot.stats.active_bytes == 0);
    assert(snapshot.allocations_since_previous == 0);
    assert(snapshot.bytes_requested_since_previous == 0);
    assert(snapshot.interval_peak_active_bytes == 100);

    assert(memprof_track_allocation(&tracker, &second, 150, "second") ==
           MEMPROF_STATUS_OK);
    assert(memprof_take_snapshot(&tracker, &snapshot) == MEMPROF_STATUS_OK);
    assert(snapshot.sequence == 3);
    assert(snapshot.stats.active_allocations == 1);
    assert(snapshot.stats.active_bytes == 150);
    assert(snapshot.stats.peak_active_bytes == 150);
    assert(snapshot.allocations_since_previous == 1);
    assert(snapshot.bytes_requested_since_previous == 150);
    assert(snapshot.interval_peak_active_bytes == 150);

    assert(memprof_track_release(&tracker, &second) == MEMPROF_STATUS_OK);
    assert(memprof_take_snapshot(&tracker, &snapshot) == MEMPROF_STATUS_OK);
    assert(snapshot.sequence == 4);
    assert(snapshot.stats.active_bytes == 0);
    assert(snapshot.allocations_since_previous == 0);
    assert(snapshot.interval_peak_active_bytes == 150);
    assert(memprof_snapshot_count(&tracker) == 4);
    assert(memprof_get_snapshot(&tracker, 2, &snapshot));
    assert(snapshot.sequence == 3);
    assert(!memprof_get_snapshot(&tracker, 4, &snapshot));
    for (index = 4; index < 11; ++index) {
        assert(memprof_take_snapshot(&tracker, &snapshot) == MEMPROF_STATUS_OK);
    }
    assert(memprof_snapshot_count(&tracker) == 11);
    assert(memprof_get_snapshot(&tracker, 10, &snapshot));
    assert(snapshot.sequence == 11);
    memprof_tracker_destroy(&tracker);
}

static void test_report_output(void)
{
    int released;
    int active;
    char output[4096];
    size_t output_size;
    FILE *stream = tmpfile();
    memprof_tracker_t tracker;
    memprof_snapshot_t snapshot;

    assert(stream != NULL);
    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    assert(memprof_write_report(NULL, &tracker) ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_write_report(stream, NULL) ==
           MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_track_allocation(&tracker, &released, 16, "released") ==
           MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &active, 32, "active") ==
           MEMPROF_STATUS_OK);
    assert(memprof_take_snapshot(&tracker, &snapshot) == MEMPROF_STATUS_OK);
    assert(memprof_track_release(&tracker, &released) == MEMPROF_STATUS_OK);
    assert(memprof_write_report(stream, &tracker) == MEMPROF_STATUS_OK);
    assert(fflush(stream) == 0);
    rewind(stream);
    output_size = fread(output, 1, sizeof(output) - 1, stream);
    assert(!ferror(stream));
    output[output_size] = '\0';
    assert(strstr(output, "MemProf Report") != NULL);
    assert(strstr(output, "Heap Statistics") != NULL);
    assert(strstr(output, "Allocation Site Analysis") != NULL);
    assert(strstr(output, "Largest active site: active (32 bytes)") != NULL);
    assert(strstr(output, "Outstanding Allocations (Potential Leaks)") != NULL);
    assert(strstr(output, "Count: 1 | Bytes: 32") != NULL);
    assert(strstr(output, "site=active") != NULL);
    assert(strstr(output, "Heap Snapshots") != NULL);
    assert(fclose(stream) == 0);
    memprof_tracker_destroy(&tracker);
}

static void test_statistics_overflow(void)
{
    int first;
    int second;
    memprof_tracker_t tracker;
    memprof_heap_stats_t stats;

    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &first, SIZE_MAX, "large") ==
           MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &second, 1, "overflow") ==
           MEMPROF_STATUS_OVERFLOW);
    assert(memprof_record_count(&tracker) == 1);
    assert(memprof_tracked_count(&tracker) == 1);
    assert(memprof_get_heap_stats(&tracker, &stats));
    assert(stats.total_allocations == 1);
    assert(stats.total_bytes_requested == SIZE_MAX);
    assert(stats.active_bytes == SIZE_MAX);
    assert(stats.peak_active_bytes == SIZE_MAX);
    assert(memprof_site_count(&tracker) == 1);
    assert(memprof_get_site_stats(&tracker, 0, &(memprof_site_stats_t){0}));

    assert(memprof_track_release(&tracker, &first) == MEMPROF_STATUS_OK);
    assert(memprof_track_allocation(&tracker, &second, 1, "overflow") ==
           MEMPROF_STATUS_OVERFLOW);
    assert(memprof_get_heap_stats(&tracker, &stats));
    assert(stats.total_releases == 1);
    assert(stats.total_bytes_released == SIZE_MAX);
    assert(stats.active_allocations == 0);
    assert(stats.active_bytes == 0);
    assert(stats.peak_active_bytes == SIZE_MAX);
    assert(memprof_record_count(&tracker) == 1);
    memprof_tracker_destroy(&tracker);
}

int main(void)
{
    test_allocation_and_release();
    test_invalid_and_duplicate_events();
    test_tracker_growth();
    test_largest_site_tie();
    test_leak_detection();
    test_snapshots();
    test_report_output();
    test_statistics_overflow();
    puts("test_tracker: PASS");
    return EXIT_SUCCESS;
}
