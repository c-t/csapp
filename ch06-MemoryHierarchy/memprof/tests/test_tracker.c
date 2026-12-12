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
    assert(memprof_get_record(&tracker, 2, &record));
    assert(record.address == (uintptr_t)first);
    assert(record.size == 24);
    assert(strcmp(record.site, "reused") == 0);
    assert(record.sequence == 3);
    assert(record.active);
    assert(memprof_track_release(&tracker, second) == MEMPROF_STATUS_OK);
    assert(memprof_track_release(&tracker, first) == MEMPROF_STATUS_OK);
    assert(memprof_tracked_count(&tracker) == 0);

    memprof_tracker_destroy(&tracker);
    free(first);
    free(second);
}

static void test_invalid_and_duplicate_events(void)
{
    int allocation;
    memprof_tracker_t tracker;

    assert(memprof_tracker_init(NULL) == MEMPROF_STATUS_INVALID_ARGUMENT);
    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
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
    memprof_tracker_destroy(&tracker);
}

static void test_tracker_growth(void)
{
    enum { ALLOCATION_COUNT = 17 };
    void *allocations[ALLOCATION_COUNT];
    memprof_tracker_t tracker;
    size_t index;

    assert(memprof_tracker_init(&tracker) == MEMPROF_STATUS_OK);
    for (index = 0; index < ALLOCATION_COUNT; ++index) {
        allocations[index] = malloc(1);
        assert(allocations[index] != NULL);
        assert(memprof_track_allocation(&tracker, allocations[index],
                                        index + 1, "growth") ==
               MEMPROF_STATUS_OK);
    }
    assert(memprof_tracked_count(&tracker) == ALLOCATION_COUNT);
    assert(memprof_record_count(&tracker) == ALLOCATION_COUNT);

    for (index = ALLOCATION_COUNT; index > 0; --index) {
        assert(memprof_track_release(&tracker, allocations[index - 1]) ==
               MEMPROF_STATUS_OK);
        free(allocations[index - 1]);
    }
    assert(memprof_tracked_count(&tracker) == 0);
    assert(memprof_record_count(&tracker) == ALLOCATION_COUNT);
    memprof_tracker_destroy(&tracker);
}

int main(void)
{
    test_allocation_and_release();
    test_invalid_and_duplicate_events();
    test_tracker_growth();
    puts("test_tracker: PASS");
    return EXIT_SUCCESS;
}
