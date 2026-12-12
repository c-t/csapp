#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../include/memprof.h"

static void release_all_except(memprof_tracker_t *tracker, void **allocations,
                               size_t count, size_t excluded_index)
{
    size_t index;

    for (index = 0; index < count; ++index) {
        if (index != excluded_index && allocations[index] != NULL) {
            (void)memprof_track_release(tracker, allocations[index]);
            free(allocations[index]);
            allocations[index] = NULL;
        }
    }
}

static void release_all(memprof_tracker_t *tracker, void **allocations,
                        size_t count)
{
    release_all_except(tracker, allocations, count, SIZE_MAX);
}

static int take_snapshot(memprof_tracker_t *tracker)
{
    memprof_snapshot_t snapshot;
    memprof_status_t status = memprof_take_snapshot(tracker, &snapshot);

    if (status != MEMPROF_STATUS_OK) {
        fprintf(stderr, "Unable to take heap snapshot: %s\n",
                memprof_status_string(status));
        return -1;
    }

    return 0;
}

static int run_demo(void)
{
    enum {
        INITIAL_ALLOCATION_COUNT = 3,
        GROWTH_ALLOCATION_INDEX = 3,
        DEMO_ALLOCATION_COUNT = 4
    };
    const size_t allocation_sizes[] = {128, 256, 64};
    const char *allocation_sites[] = {"parser", "cache", "workspace"};
    void *allocations[DEMO_ALLOCATION_COUNT] = {NULL};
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
    for (index = 0; index < INITIAL_ALLOCATION_COUNT; ++index) {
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

    if (take_snapshot(&tracker) != 0) {
        release_all(&tracker, allocations,
                    sizeof(allocations) / sizeof(allocations[0]));
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    allocations[GROWTH_ALLOCATION_INDEX] = malloc(512);
    if (allocations[GROWTH_ALLOCATION_INDEX] == NULL) {
        perror("malloc");
        release_all(&tracker, allocations, INITIAL_ALLOCATION_COUNT);
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }
    status = memprof_track_allocation(&tracker,
                                      allocations[GROWTH_ALLOCATION_INDEX],
                                      512, "growth");
    if (status != MEMPROF_STATUS_OK) {
        fprintf(stderr, "Unable to track allocation: %s\n",
                memprof_status_string(status));
        free(allocations[GROWTH_ALLOCATION_INDEX]);
        allocations[GROWTH_ALLOCATION_INDEX] = NULL;
        release_all(&tracker, allocations, INITIAL_ALLOCATION_COUNT);
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }
    printf("ALLOC %p (512 bytes, site=growth) | active allocations: %zu\n",
           allocations[GROWTH_ALLOCATION_INDEX],
           memprof_tracked_count(&tracker));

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
    if (take_snapshot(&tracker) != 0) {
        release_all(&tracker, allocations,
                    sizeof(allocations) / sizeof(allocations[0]));
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    release_all_except(&tracker, allocations,
                       sizeof(allocations) / sizeof(allocations[0]),
                       GROWTH_ALLOCATION_INDEX);
    if (take_snapshot(&tracker) != 0) {
        release_all(&tracker, allocations,
                    sizeof(allocations) / sizeof(allocations[0]));
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    status = memprof_write_report(stdout, &tracker);
    if (status != MEMPROF_STATUS_OK) {
        fprintf(stderr, "Unable to write MemProf report: %s\n",
                memprof_status_string(status));
        release_all(&tracker, allocations,
                    sizeof(allocations) / sizeof(allocations[0]));
        memprof_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    free(allocations[GROWTH_ALLOCATION_INDEX]);
    allocations[GROWTH_ALLOCATION_INDEX] = NULL;
    memprof_tracker_destroy(&tracker);
    puts("\nDemo memory cleanup complete");
    return EXIT_SUCCESS;
}

static int print_help(FILE *stream, const char *program_name)
{
    if (fprintf(stream,
                "MemProf v%s\n"
                "Usage: %s [demo|help|version]\n\n"
                "Modes:\n"
                "  demo     Run allocation tracking and report demonstration\n"
                "  help     Show this help message\n"
                "  version  Show the MemProf version\n\n"
                "With no mode, MemProf runs the demo.\n",
                MEMPROF_VERSION, program_name) < 0 ||
        ferror(stream)) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "demo") == 0)) {
        return run_demo();
    }

    if (argc == 2 && strcmp(argv[1], "help") == 0) {
        return print_help(stdout, argv[0]);
    }

    if (argc == 2 && strcmp(argv[1], "version") == 0) {
        if (printf("MemProf v%s\n", MEMPROF_VERSION) < 0 || ferror(stdout)) {
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }

    fprintf(stderr, "Invalid command or arguments.\n");
    (void)print_help(stderr, argv[0]);
    return EXIT_FAILURE;
}
