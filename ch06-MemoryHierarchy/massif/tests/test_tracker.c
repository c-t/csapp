#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    assert(massif_track_allocation(&tracker, first, 40, "parser") ==
           MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, second, 80, "cache") ==
           MASSIF_STATUS_OK);
    assert(massif_is_tracked(&tracker, first));
    assert(massif_is_tracked(&tracker, second));
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 2);
    assert(stats.current_bytes == 120);
    assert(stats.peak_bytes == 120);

    assert(massif_track_allocation(&tracker, first, 40, "parser") ==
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

    assert(massif_track_allocation(&tracker, first, 24, "parser") ==
           MASSIF_STATUS_OK);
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
    massif_snapshot_t snapshot;
    massif_context_usage_t context;
    size_t index;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    for (index = 0; index < sizeof(allocations) / sizeof(allocations[0]);
         ++index) {
        assert(massif_track_allocation(&tracker, &allocations[index],
                                       index == 0 ? 0 : index,
                                       index == 0 ? "empty" : "array") ==
               MASSIF_STATUS_OK);
    }
    assert(massif_get_heap_stats(&tracker, &stats));
    assert(stats.active_allocations == 20);
    assert(stats.current_bytes == 190);
    assert(stats.peak_bytes == 190);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.context_count == 2);
    assert(massif_get_snapshot_context(&tracker, 0, 0, &context));
    assert(strcmp(context.label, "empty") == 0);
    assert(context.active_allocations == 1);
    assert(context.current_bytes == 0);
    assert(massif_get_snapshot_context(&tracker, 0, 1, &context));
    assert(strcmp(context.label, "array") == 0);
    assert(context.active_allocations == 19);
    assert(context.current_bytes == 190);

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
    assert(massif_track_allocation(&tracker, &first, SIZE_MAX, "huge") ==
           MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, &second, 1, "small") ==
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
    assert(massif_track_allocation(NULL, &allocation, 1, "test") ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_track_allocation(&tracker, NULL, 1, "test") ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_track_allocation(&tracker, &allocation, 1, NULL) ==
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
    assert(!massif_get_snapshot_context(NULL, 0, 0, NULL));
    assert(!massif_get_snapshot_context(&tracker, 0, 0, NULL));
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
    massif_context_usage_t context;
    char parser_label[] = "parser";
    size_t index;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 1);
    assert(snapshot.active_allocations == 0);
    assert(snapshot.current_bytes == 0);
    assert(snapshot.lifetime_peak_bytes == 0);
    assert(snapshot.interval_peak_bytes == 0);

    assert(massif_track_allocation(&tracker, &first, 100, parser_label) ==
           MASSIF_STATUS_OK);
    parser_label[0] = 'P';
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 2);
    assert(snapshot.active_allocations == 1);
    assert(snapshot.current_bytes == 100);
    assert(snapshot.lifetime_peak_bytes == 100);
    assert(snapshot.interval_peak_bytes == 100);
    assert(snapshot.context_count == 1);
    assert(massif_get_snapshot_context(&tracker, 1, 0, &context));
    assert(context.active_allocations == 1);
    assert(context.current_bytes == 100);
    assert(strcmp(context.label, "parser") == 0);

    assert(massif_track_allocation(&tracker, &second, 80, "cache") ==
           MASSIF_STATUS_OK);
    assert(massif_track_allocation(&tracker, &third, 20, "parser") ==
           MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 3);
    assert(snapshot.active_allocations == 3);
    assert(snapshot.current_bytes == 200);
    assert(snapshot.lifetime_peak_bytes == 200);
    assert(snapshot.interval_peak_bytes == 200);
    assert(snapshot.context_count == 2);
    assert(massif_get_snapshot_context(&tracker, 2, 0, &context));
    assert(strcmp(context.label, "parser") == 0);
    assert(context.active_allocations == 2);
    assert(context.current_bytes == 120);
    assert(massif_get_snapshot_context(&tracker, 2, 1, &context));
    assert(strcmp(context.label, "cache") == 0);
    assert(context.active_allocations == 1);
    assert(context.current_bytes == 80);
    assert(!massif_get_snapshot_context(&tracker, 2, 2, &context));

    assert(massif_get_snapshot(&tracker, 1, &stored));
    assert(stored.current_bytes == 100);
    assert(stored.lifetime_peak_bytes == 100);
    assert(stored.interval_peak_bytes == 100);
    assert(massif_get_snapshot_context(&tracker, 1, 0, &context));
    assert(strcmp(context.label, "parser") == 0);
    assert(context.current_bytes == 100);

    assert(massif_track_release(&tracker, &second) == MASSIF_STATUS_OK);
    assert(massif_track_release(&tracker, &first) == MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 4);
    assert(snapshot.active_allocations == 1);
    assert(snapshot.current_bytes == 20);
    assert(snapshot.lifetime_peak_bytes == 200);
    assert(snapshot.interval_peak_bytes == 200);
    assert(snapshot.context_count == 1);
    assert(massif_get_snapshot_context(&tracker, 3, 0, &context));
    assert(strcmp(context.label, "parser") == 0);
    assert(context.active_allocations == 1);
    assert(context.current_bytes == 20);
    assert(!massif_get_snapshot_context(&tracker, 3, 1, &context));

    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 5);
    assert(snapshot.interval_peak_bytes == 20);

    assert(massif_track_release(&tracker, &third) == MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 6);
    assert(snapshot.current_bytes == 0);
    assert(snapshot.lifetime_peak_bytes == 200);
    assert(snapshot.interval_peak_bytes == 20);
    assert(snapshot.context_count == 0);
    assert(!massif_get_snapshot_context(&tracker, 5, 0, &context));

    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 7);
    assert(snapshot.interval_peak_bytes == 0);

    assert(massif_track_allocation(&tracker, &third, 50, "parser") ==
           MASSIF_STATUS_OK);
    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.sequence == 8);
    assert(snapshot.current_bytes == 50);
    assert(snapshot.lifetime_peak_bytes == 200);
    assert(snapshot.interval_peak_bytes == 50);
    assert(snapshot.context_count == 1);
    assert(massif_get_snapshot_context(&tracker, 7, 0, &context));
    assert(strcmp(context.label, "parser") == 0);
    assert(context.active_allocations == 1);
    assert(context.current_bytes == 50);

    assert(massif_snapshot_count(&tracker) == 8);
    assert(massif_get_snapshot(&tracker, 7, &stored));
    assert(stored.sequence == 8);
    assert(stored.current_bytes == 50);
    assert(!massif_get_snapshot(&tracker, 8, &stored));

    for (index = 0; index < 12; ++index) {
        assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
        assert(snapshot.sequence == 9 + index);
        assert(snapshot.interval_peak_bytes == 50);
        assert(snapshot.context_count == 1);
        assert(massif_get_snapshot_context(&tracker, 8 + index, 0,
                                           &context));
        assert(context.current_bytes == 50);
    }
    assert(massif_snapshot_count(&tracker) == 20);
    assert(massif_track_release(&tracker, &third) == MASSIF_STATUS_OK);
    massif_tracker_destroy(&tracker);
}

static void test_context_table_growth(void)
{
    int allocations[20];
    char labels[20][16];
    massif_tracker_t tracker;
    massif_snapshot_t snapshot;
    massif_context_usage_t context;
    size_t index;
    size_t expected_bytes = 0;

    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    for (index = 0; index < 20; ++index) {
        assert(snprintf(labels[index], sizeof(labels[index]), "context-%02zu",
                        index) > 0);
        assert(massif_track_allocation(&tracker, &allocations[index],
                                       index + 1, labels[index]) ==
               MASSIF_STATUS_OK);
        expected_bytes += index + 1;
    }

    assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    assert(snapshot.active_allocations == 20);
    assert(snapshot.current_bytes == expected_bytes);
    assert(snapshot.context_count == 20);
    for (index = 0; index < 20; ++index) {
        assert(massif_get_snapshot_context(&tracker, 0, index, &context));
        assert(strcmp(context.label, labels[index]) == 0);
        assert(context.active_allocations == 1);
        assert(context.current_bytes == index + 1);
    }
    assert(!massif_get_snapshot_context(&tracker, 0, 20, &context));

    for (index = 0; index < 20; ++index) {
        assert(massif_track_release(&tracker, &allocations[index]) ==
               MASSIF_STATUS_OK);
    }
    massif_tracker_destroy(&tracker);
}

static size_t read_report(FILE *stream, char *buffer, size_t buffer_size)
{
    size_t bytes_read;

    assert(buffer_size > 1);
    rewind(stream);
    bytes_read = fread(buffer, 1, buffer_size - 1, stream);
    assert(bytes_read < buffer_size - 1);
    assert(feof(stream));
    buffer[bytes_read] = '\0';
    return bytes_read;
}

static void test_report(void)
{
    int first;
    int second;
    char output[4096];
    FILE *stream = tmpfile();
    FILE *full_stream;
    massif_tracker_t tracker;

    assert(stream != NULL);
    assert(massif_tracker_init(&tracker) == MASSIF_STATUS_OK);
    assert(massif_write_report(NULL, &tracker) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_write_report(stream, NULL) ==
           MASSIF_STATUS_INVALID_ARGUMENT);
    assert(massif_write_report(stream, &tracker) == MASSIF_STATUS_OK);
    read_report(stream, output, sizeof(output));
    assert(strstr(output, "No snapshots recorded.") != NULL);
    assert(strstr(output, "Lifetime peak usage: 0 bytes") != NULL);

    assert(massif_track_allocation(&tracker, &first, 64, "parse\nstep") ==
           MASSIF_STATUS_OK);
    {
        massif_snapshot_t snapshot;
        assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    }
    assert(massif_track_allocation(&tracker, &second, 36, "cache") ==
           MASSIF_STATUS_OK);
    assert(massif_track_release(&tracker, &first) == MASSIF_STATUS_OK);
    {
        massif_snapshot_t snapshot;
        assert(massif_take_snapshot(&tracker, &snapshot) == MASSIF_STATUS_OK);
    }
    assert(massif_write_report(stream, &tracker) == MASSIF_STATUS_OK);
    read_report(stream, output, sizeof(output));
    assert(strstr(output, "Current heap usage: 36 bytes in 1 active allocation") !=
           NULL);
    assert(strstr(output, "Lifetime peak usage: 100 bytes") != NULL);
    assert(strstr(output, "Timeline (current bytes; # scaled to lifetime peak "
                          "100 bytes)") != NULL);
    assert(strstr(output, "Context \"parse\\nstep\": 1 active allocation, "
                          "64 bytes") != NULL);
    assert(strstr(output, "Context \"cache\": 1 active allocation, 36 bytes") !=
           NULL);

    full_stream = fopen("/dev/full", "w");
    if (full_stream != NULL) {
        assert(massif_write_report(full_stream, &tracker) ==
               MASSIF_STATUS_IO_ERROR);
        fclose(full_stream);
    }

    assert(massif_track_release(&tracker, &second) == MASSIF_STATUS_OK);
    massif_tracker_destroy(&tracker);
    fclose(stream);
}

int main(void)
{
    test_allocation_lifecycle();
    test_zero_size_and_growth();
    test_overflow_is_transactional();
    test_invalid_arguments();
    test_snapshots_and_interval_peaks();
    test_context_table_growth();
    test_report();
    return EXIT_SUCCESS;
}
