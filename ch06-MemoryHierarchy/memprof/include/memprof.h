#ifndef MEMPROF_H
#define MEMPROF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#define MEMPROF_VERSION "1.0"

typedef enum {
    MEMPROF_STATUS_OK = 0,
    MEMPROF_STATUS_INVALID_ARGUMENT,
    MEMPROF_STATUS_DUPLICATE_ADDRESS,
    MEMPROF_STATUS_ADDRESS_NOT_TRACKED,
    MEMPROF_STATUS_OUT_OF_MEMORY,
    MEMPROF_STATUS_OVERFLOW,
    MEMPROF_STATUS_INVALID_STATE,
    MEMPROF_STATUS_IO_ERROR
} memprof_status_t;

typedef struct {
    /* Numeric address snapshot; no pointer is retained after release. */
    uintptr_t address;
    size_t size;
    const char *site;
    size_t sequence;
    bool active;
} memprof_allocation_record_t;

typedef struct {
    size_t total_allocations;
    size_t total_releases;
    size_t total_bytes_requested;
    size_t total_bytes_released;
    size_t active_allocations;
    size_t active_bytes;
    size_t peak_active_bytes;
} memprof_heap_stats_t;

typedef struct {
    const char *site;
    size_t allocation_count;
    size_t active_allocations;
    size_t total_bytes_requested;
    size_t active_bytes;
    size_t released_bytes;
} memprof_site_stats_t;

typedef struct {
    size_t outstanding_allocations;
    size_t outstanding_bytes;
} memprof_leak_summary_t;

typedef struct {
    size_t sequence;
    memprof_heap_stats_t stats;
    size_t allocations_since_previous;
    size_t bytes_requested_since_previous;
    size_t interval_peak_active_bytes;
} memprof_snapshot_t;

typedef struct {
    memprof_allocation_record_t *records;
    size_t record_count;
    size_t record_capacity;
    memprof_heap_stats_t stats;
    memprof_site_stats_t *sites;
    size_t site_count;
    size_t site_capacity;
    memprof_snapshot_t *snapshots;
    size_t snapshot_count;
    size_t snapshot_capacity;
    size_t interval_peak_active_bytes;
} memprof_tracker_t;

memprof_status_t memprof_tracker_init(memprof_tracker_t *tracker);
void memprof_tracker_destroy(memprof_tracker_t *tracker);
/* Call after allocation succeeds and before freeing the address. */
memprof_status_t memprof_track_allocation(memprof_tracker_t *tracker,
                                          void *address, size_t size,
                                          const char *site);
/* Call before freeing the address so the tracker never retains a stale pointer. */
memprof_status_t memprof_track_release(memprof_tracker_t *tracker,
                                       void *address);
bool memprof_is_tracked(const memprof_tracker_t *tracker, const void *address);
size_t memprof_tracked_count(const memprof_tracker_t *tracker);
size_t memprof_record_count(const memprof_tracker_t *tracker);
/* Copies a record; its site string remains valid until tracker destruction. */
bool memprof_get_record(const memprof_tracker_t *tracker, size_t index,
                        memprof_allocation_record_t *record);
bool memprof_get_heap_stats(const memprof_tracker_t *tracker,
                            memprof_heap_stats_t *stats);
size_t memprof_site_count(const memprof_tracker_t *tracker);
/* Returned site labels remain valid until tracker destruction. */
bool memprof_get_site_stats(const memprof_tracker_t *tracker, size_t index,
                            memprof_site_stats_t *stats);
bool memprof_get_largest_active_site(const memprof_tracker_t *tracker,
                                     memprof_site_stats_t *stats);
bool memprof_get_leak_summary(const memprof_tracker_t *tracker,
                              memprof_leak_summary_t *summary);
/* Enumerates active records in allocation sequence order. */
bool memprof_get_leak_record(const memprof_tracker_t *tracker, size_t index,
                             memprof_allocation_record_t *record);
memprof_status_t memprof_take_snapshot(memprof_tracker_t *tracker,
                                       memprof_snapshot_t *snapshot);
size_t memprof_snapshot_count(const memprof_tracker_t *tracker);
bool memprof_get_snapshot(const memprof_tracker_t *tracker, size_t index,
                          memprof_snapshot_t *snapshot);
memprof_status_t memprof_write_report(FILE *stream,
                                      const memprof_tracker_t *tracker);
const char *memprof_status_string(memprof_status_t status);

#endif
