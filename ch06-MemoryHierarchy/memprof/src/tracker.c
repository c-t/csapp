#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../include/memprof.h"

static size_t find_address(const memprof_tracker_t *tracker,
                           const void *address)
{
    size_t index;

    for (index = 0; index < tracker->count; ++index) {
        if (tracker->addresses[index] == address) {
            return index;
        }
    }

    return tracker->count;
}

memprof_status_t memprof_tracker_init(memprof_tracker_t *tracker)
{
    if (tracker == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }

    tracker->addresses = NULL;
    tracker->count = 0;
    tracker->capacity = 0;
    return MEMPROF_STATUS_OK;
}

void memprof_tracker_destroy(memprof_tracker_t *tracker)
{
    if (tracker == NULL) {
        return;
    }

    free(tracker->addresses);
    tracker->addresses = NULL;
    tracker->count = 0;
    tracker->capacity = 0;
}

memprof_status_t memprof_track_allocation(memprof_tracker_t *tracker,
                                          void *address)
{
    void **new_addresses;
    size_t new_capacity;

    if (tracker == NULL || address == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }
    if (find_address(tracker, address) != tracker->count) {
        return MEMPROF_STATUS_DUPLICATE_ADDRESS;
    }

    if (tracker->count == tracker->capacity) {
        if (tracker->capacity == 0) {
            new_capacity = 8;
        } else {
            if (tracker->capacity > SIZE_MAX / 2) {
                return MEMPROF_STATUS_OUT_OF_MEMORY;
            }
            new_capacity = tracker->capacity * 2;
        }

        if (new_capacity > SIZE_MAX / sizeof(*tracker->addresses)) {
            return MEMPROF_STATUS_OUT_OF_MEMORY;
        }

        new_addresses = realloc(tracker->addresses,
                                new_capacity * sizeof(*tracker->addresses));
        if (new_addresses == NULL) {
            return MEMPROF_STATUS_OUT_OF_MEMORY;
        }

        tracker->addresses = new_addresses;
        tracker->capacity = new_capacity;
    }

    tracker->addresses[tracker->count] = address;
    ++tracker->count;
    return MEMPROF_STATUS_OK;
}

memprof_status_t memprof_track_release(memprof_tracker_t *tracker,
                                       void *address)
{
    size_t index;

    if (tracker == NULL || address == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }

    index = find_address(tracker, address);
    if (index == tracker->count) {
        return MEMPROF_STATUS_ADDRESS_NOT_TRACKED;
    }

    if (index + 1 < tracker->count) {
        memmove(&tracker->addresses[index],
                &tracker->addresses[index + 1],
                (tracker->count - index - 1) * sizeof(*tracker->addresses));
    }
    --tracker->count;
    return MEMPROF_STATUS_OK;
}

bool memprof_is_tracked(const memprof_tracker_t *tracker, const void *address)
{
    return tracker != NULL && address != NULL &&
           find_address(tracker, address) != tracker->count;
}

size_t memprof_tracked_count(const memprof_tracker_t *tracker)
{
    return tracker == NULL ? 0 : tracker->count;
}

const char *memprof_status_string(memprof_status_t status)
{
    switch (status) {
    case MEMPROF_STATUS_OK:
        return "success";
    case MEMPROF_STATUS_INVALID_ARGUMENT:
        return "invalid argument";
    case MEMPROF_STATUS_DUPLICATE_ADDRESS:
        return "address already tracked";
    case MEMPROF_STATUS_ADDRESS_NOT_TRACKED:
        return "address not tracked";
    case MEMPROF_STATUS_OUT_OF_MEMORY:
        return "out of memory";
    }

    return "unknown status";
}
