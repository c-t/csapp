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

int main(void)
{
    const size_t allocation_sizes[] = {128, 256, 64};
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

        status = memprof_track_allocation(&tracker, allocations[index]);
        if (status != MEMPROF_STATUS_OK) {
            fprintf(stderr, "Unable to track allocation: %s\n",
                    memprof_status_string(status));
            free(allocations[index]);
            allocations[index] = NULL;
            release_all(&tracker, allocations, index);
            memprof_tracker_destroy(&tracker);
            return EXIT_FAILURE;
        }

        printf("ALLOC %p | active allocations: %zu\n", allocations[index],
               memprof_tracked_count(&tracker));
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

    release_all(&tracker, allocations,
                sizeof(allocations) / sizeof(allocations[0]));
    printf("Cleanup complete | active allocations: %zu\n",
           memprof_tracked_count(&tracker));
    memprof_tracker_destroy(&tracker);
    return EXIT_SUCCESS;
}
