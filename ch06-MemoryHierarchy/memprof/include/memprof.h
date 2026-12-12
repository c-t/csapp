#ifndef MEMPROF_H
#define MEMPROF_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    MEMPROF_STATUS_OK = 0,
    MEMPROF_STATUS_INVALID_ARGUMENT,
    MEMPROF_STATUS_DUPLICATE_ADDRESS,
    MEMPROF_STATUS_ADDRESS_NOT_TRACKED,
    MEMPROF_STATUS_OUT_OF_MEMORY
} memprof_status_t;

typedef struct {
    void **addresses;
    size_t count;
    size_t capacity;
} memprof_tracker_t;

memprof_status_t memprof_tracker_init(memprof_tracker_t *tracker);
void memprof_tracker_destroy(memprof_tracker_t *tracker);
/* Call after allocation succeeds and before freeing the address. */
memprof_status_t memprof_track_allocation(memprof_tracker_t *tracker,
                                          void *address);
/* Call before freeing the address so the tracker never retains a stale pointer. */
memprof_status_t memprof_track_release(memprof_tracker_t *tracker,
                                       void *address);
bool memprof_is_tracked(const memprof_tracker_t *tracker, const void *address);
size_t memprof_tracked_count(const memprof_tracker_t *tracker);
const char *memprof_status_string(memprof_status_t status);

#endif
