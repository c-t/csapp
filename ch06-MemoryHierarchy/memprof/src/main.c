#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/memprof.h"

static void release_all(memprof_tracker_t *tracker, void **allocations,
                        size_t count)
{
    size_t index;

    for (index = 0; index < count; ++index) {
        if (allocations[index] != NULL) {
            (void)memprof_track_release(tracker, allocations[index]);
            free(allocations[index]);
        }
    }
}

static int print_records(const memprof_tracker_t *tracker)
{
    size_t index;

    puts("\nAllocation Records");
    for (index = 0; index < memprof_record_count(tracker); ++index) {
        memprof_allocation_record_t record;

        if (!memprof_get_record(tracker, index, &record)) {
            fprintf(stderr, "Unable to read allocation record %zu\n", index);
            return -1;
        }

        printf("#%zu 0x%" PRIxPTR " | %zu bytes | site=%s | %s\n",
               record.sequence, record.address, record.size, record.site,
               record.active ? "active" : "released");
    }

    return 0;
}

static int print_heap_stats(const memprof_tracker_t *tracker)
{
    memprof_heap_stats_t stats;

    if (!memprof_get_heap_stats(tracker, &stats)) {
        fprintf(stderr, "Unable to read heap statistics\n");
        return -1;
    }

    puts("\nHeap Statistics");
    printf("Total allocations     : %zu\n", stats.total_allocations);
    printf("Total releases        : %zu\n", stats.total_releases);
    printf("Total bytes requested : %zu\n", stats.total_bytes_requested);
    printf("Total bytes released  : %zu\n", stats.total_bytes_released);
    printf("Active allocations    : %zu\n", stats.active_allocations);
    printf("Active bytes          : %zu\n", stats.active_bytes);
    printf("Peak active bytes     : %zu\n", stats.peak_active_bytes);
    return 0;
}

static int print_site_stats(const memprof_tracker_t *tracker)
{
    size_t index;
    memprof_site_stats_t largest_site;

    puts("\nAllocation Site Analysis");
    for (index = 0; index < memprof_site_count(tracker); ++index) {
        memprof_site_stats_t stats;

        if (!memprof_get_site_stats(tracker, index, &stats)) {
            fprintf(stderr, "Unable to read site statistics %zu\n", index);
            return -1;
        }

        printf("%s | allocations=%zu active=%zu requested=%zu "
               "active-bytes=%zu released-bytes=%zu\n",
               stats.site, stats.allocation_count, stats.active_allocations,
               stats.total_bytes_requested, stats.active_bytes,
               stats.released_bytes);
    }

    if (memprof_get_largest_active_site(tracker, &largest_site)) {
        printf("Largest active site: %s (%zu bytes)\n", largest_site.site,
               largest_site.active_bytes);
    } else {
        puts("Largest active site: none");
    }

    return 0;
}

static int print_leaks(const memprof_tracker_t *tracker)
{
    memprof_leak_summary_t summary;
    size_t index;

    if (!memprof_get_leak_summary(tracker, &summary)) {
        fprintf(stderr, "Unable to read leak summary\n");
        return -1;
    }

    puts("\nOutstanding Allocations (Potential Leaks)");
    printf("Count: %zu | Bytes: %zu\n", summary.outstanding_allocations,
           summary.outstanding_bytes);
    for (index = 0; index < summary.outstanding_allocations; ++index) {
        memprof_allocation_record_t record;

        if (!memprof_get_leak_record(tracker, index, &record)) {
            fprintf(stderr, "Unable to read outstanding allocation %zu\n",
                    index);
            return -1;
        }

        printf("#%zu 0x%" PRIxPTR " | %zu bytes | site=%s\n",
               record.sequence, record.address, record.size, record.site);
    }

    return 0;
}

int main(void)
{
    const size_t allocation_sizes[] = {128, 256, 64};
    const char *allocation_sites[] = {"parser", "cache", "workspace"};
    void *allocations[sizeof(allocation_sizes) / sizeof(allocation_sizes[0])] = {
        NULL
    };
    memprof_tracker_t tracker;
    memprof_status_t status;
    size_t index;

    status = memprof_tracker_init(&tracker);
    if (status != MEMPROF_STATUS_OK) {
        fprintf(stderr, "Unable to initialize tracker: %s\n",
                memprof_status_string(status));
        return EXIT_FAILURE;
    }

    puts("MemProf - Allocation Tracking Demo");
    for (index = 0; index < sizeof(allocation_sizes) / sizeof(allocation_sizes[0]);
         ++index) {
        allocations[index] = malloc(allocation_sizes[index]);
        if (allocations[index] == NULL) {
            perror("malloc");
            release_all(&tracker, allocations, index);
            memprof_tracker_destroy(&tracker);
            return EXIT_FAILURE;
        }

        status = memprof_track_allocation(&tracker, allocations[index],
                                          allocation_sizes[index],
                                          allocation_sites[index]);
        if (status != MEMPROF_STATUS_OK) {
            fprintf(stderr, "Unable to track allocation: %s\n",
                    memprof_status_string(status));
            free(allocations[index]);
            allocations[index] = NULL;
            release_all(&tracker, allocations, index);
            memprof_tracker_destroy(&tracker);
            return EXIT_FAILURE;
        }

        printf("ALLOC %p (%zu bytes, site=%s) | active allocations: %zu\n",
               allocations[index], allocation_sizes[index],
               allocation_sites[index], memprof_tracked_count(&tracker));
    }

    status = memprof_track_release(&tracker, allocations[1]);
    if (status != MEMPROF_STATUS_OK) {
        fprintf(stderr, "Unable to track release: %s\n",
                memprof_status_string(status));
        release_all(&tracker, allocations,
                    sizeof(allocations) / sizeof(allocations[0]));
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    printf("FREE  %p | active allocations: %zu\n", allocations[1],
           memprof_tracked_count(&tracker));
    free(allocations[1]);
    allocations[1] = NULL;

    if (print_records(&tracker) != 0 || print_heap_stats(&tracker) != 0 ||
        print_site_stats(&tracker) != 0 || print_leaks(&tracker) != 0) {
        release_all(&tracker, allocations,
                    sizeof(allocations) / sizeof(allocations[0]));
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    release_all(&tracker, allocations,
                sizeof(allocations) / sizeof(allocations[0]));
    printf("\nCleanup complete | active allocations: %zu\n",
           memprof_tracked_count(&tracker));
    memprof_tracker_destroy(&tracker);
    return EXIT_SUCCESS;
}
