#ifndef MASSIF_H
#define MASSIF_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    MASSIF_STATUS_OK = 0,
    MASSIF_STATUS_INVALID_ARGUMENT,
    MASSIF_STATUS_DUPLICATE_ADDRESS,
    MASSIF_STATUS_ADDRESS_NOT_TRACKED,
    MASSIF_STATUS_OUT_OF_MEMORY,
    MASSIF_STATUS_OVERFLOW,
    MASSIF_STATUS_INVALID_STATE
} massif_status_t;

typedef struct {
    void *address;
    size_t requested_bytes;
} massif_active_allocation_t;

typedef struct {
    size_t active_allocations;
    size_t current_bytes;
    size_t peak_bytes;
} massif_heap_stats_t;

typedef struct {
    size_t sequence;
    size_t active_allocations;
    size_t current_bytes;
    size_t lifetime_peak_bytes;
    size_t interval_peak_bytes;
} massif_snapshot_t;

typedef struct {
    massif_active_allocation_t *allocations;
    size_t allocation_count;
    size_t allocation_capacity;
    massif_heap_stats_t stats;
    massif_snapshot_t *snapshots;
    size_t snapshot_count;
    size_t snapshot_capacity;
    size_t interval_peak_bytes;
} massif_tracker_t;

massif_status_t massif_tracker_init(massif_tracker_t *tracker);
void massif_tracker_destroy(massif_tracker_t *tracker);
/* Call after allocation succeeds and before freeing the address. */
massif_status_t massif_track_allocation(massif_tracker_t *tracker,
                                        void *address, size_t requested_bytes);
/* Call before freeing the address so the tracker retains no stale pointer. */
massif_status_t massif_track_release(massif_tracker_t *tracker, void *address);
bool massif_is_tracked(const massif_tracker_t *tracker, const void *address);
bool massif_get_heap_stats(const massif_tracker_t *tracker,
                           massif_heap_stats_t *stats);
massif_status_t massif_take_snapshot(massif_tracker_t *tracker,
                                     massif_snapshot_t *snapshot);
size_t massif_snapshot_count(const massif_tracker_t *tracker);
bool massif_get_snapshot(const massif_tracker_t *tracker, size_t index,
                         massif_snapshot_t *snapshot);
const char *massif_status_string(massif_status_t status);

#endif
