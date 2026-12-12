#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../include/memprof.h"

static size_t find_active_address(const memprof_tracker_t *tracker,
                                  uintptr_t address)
{
    size_t index = tracker->record_count;

    while (index > 0) {
        --index;
        if (tracker->records[index].address == address &&
            tracker->records[index].active) {
            return index;
        }
    }

    return tracker->record_count;
}

static memprof_status_t reserve_record(memprof_tracker_t *tracker)
{
    memprof_allocation_record_t *new_records;
    size_t new_capacity;

    if (tracker->record_count < tracker->record_capacity) {
        return MEMPROF_STATUS_OK;
    }

    if (tracker->record_capacity == 0) {
        new_capacity = 8;
    } else {
        if (tracker->record_capacity > SIZE_MAX / 2) {
            return MEMPROF_STATUS_OUT_OF_MEMORY;
        }
        new_capacity = tracker->record_capacity * 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(*tracker->records)) {
        return MEMPROF_STATUS_OUT_OF_MEMORY;
    }

    new_records = realloc(tracker->records,
                          new_capacity * sizeof(*tracker->records));
    if (new_records == NULL) {
        return MEMPROF_STATUS_OUT_OF_MEMORY;
    }

    tracker->records = new_records;
    tracker->record_capacity = new_capacity;
    return MEMPROF_STATUS_OK;
}

static char *copy_site(const char *site)
{
    size_t length = strlen(site);
    char *copy;

    if (length == SIZE_MAX) {
        return NULL;
    }

    copy = malloc(length + 1);
    if (copy != NULL) {
        memcpy(copy, site, length + 1);
    }

    return copy;
}

memprof_status_t memprof_tracker_init(memprof_tracker_t *tracker)
{
    if (tracker == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }

    tracker->records = NULL;
    tracker->record_count = 0;
    tracker->record_capacity = 0;
    tracker->stats = (memprof_heap_stats_t){0};
    return MEMPROF_STATUS_OK;
}

void memprof_tracker_destroy(memprof_tracker_t *tracker)
{
    size_t index;

    if (tracker == NULL) {
        return;
    }

    for (index = 0; index < tracker->record_count; ++index) {
        free((void *)tracker->records[index].site);
    }
    free(tracker->records);
    tracker->records = NULL;
    tracker->record_count = 0;
    tracker->record_capacity = 0;
    tracker->stats = (memprof_heap_stats_t){0};
}

memprof_status_t memprof_track_allocation(memprof_tracker_t *tracker,
                                          void *address, size_t size,
                                          const char *site)
{
    memprof_status_t status;
    uintptr_t address_value;
    char *site_copy;

    if (tracker == NULL || address == NULL || site == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }

    address_value = (uintptr_t)address;
    if (find_active_address(tracker, address_value) != tracker->record_count) {
        return MEMPROF_STATUS_DUPLICATE_ADDRESS;
    }
    if (tracker->stats.total_allocations == SIZE_MAX ||
        tracker->stats.active_allocations == SIZE_MAX ||
        size > SIZE_MAX - tracker->stats.total_bytes_requested ||
        size > SIZE_MAX - tracker->stats.active_bytes) {
        return MEMPROF_STATUS_OVERFLOW;
    }

    status = reserve_record(tracker);
    if (status != MEMPROF_STATUS_OK) {
        return status;
    }

    site_copy = copy_site(site);
    if (site_copy == NULL) {
        return MEMPROF_STATUS_OUT_OF_MEMORY;
    }

    tracker->records[tracker->record_count].address = address_value;
    tracker->records[tracker->record_count].size = size;
    tracker->records[tracker->record_count].site = site_copy;
    tracker->records[tracker->record_count].sequence =
        tracker->record_count + 1;
    tracker->records[tracker->record_count].active = true;
    ++tracker->record_count;
    ++tracker->stats.total_allocations;
    ++tracker->stats.active_allocations;
    tracker->stats.total_bytes_requested += size;
    tracker->stats.active_bytes += size;
    if (tracker->stats.active_bytes > tracker->stats.peak_active_bytes) {
        tracker->stats.peak_active_bytes = tracker->stats.active_bytes;
    }
    return MEMPROF_STATUS_OK;
}

memprof_status_t memprof_track_release(memprof_tracker_t *tracker,
                                       void *address)
{
    size_t index;

    if (tracker == NULL || address == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }

    index = find_active_address(tracker, (uintptr_t)address);
    if (index == tracker->record_count) {
        return MEMPROF_STATUS_ADDRESS_NOT_TRACKED;
    }

    if (tracker->stats.total_releases == SIZE_MAX ||
        tracker->records[index].size >
            SIZE_MAX - tracker->stats.total_bytes_released) {
        return MEMPROF_STATUS_OVERFLOW;
    }
    if (tracker->stats.active_allocations == 0 ||
        tracker->stats.active_bytes < tracker->records[index].size ||
        tracker->stats.active_allocations > tracker->stats.total_allocations) {
        return MEMPROF_STATUS_INVALID_STATE;
    }

    tracker->records[index].active = false;
    ++tracker->stats.total_releases;
    --tracker->stats.active_allocations;
    tracker->stats.active_bytes -= tracker->records[index].size;
    tracker->stats.total_bytes_released += tracker->records[index].size;
    return MEMPROF_STATUS_OK;
}

bool memprof_is_tracked(const memprof_tracker_t *tracker, const void *address)
{
    return tracker != NULL && address != NULL &&
           find_active_address(tracker, (uintptr_t)address) !=
               tracker->record_count;
}

size_t memprof_tracked_count(const memprof_tracker_t *tracker)
{
    return tracker == NULL ? 0 : tracker->stats.active_allocations;
}

size_t memprof_record_count(const memprof_tracker_t *tracker)
{
    return tracker == NULL ? 0 : tracker->record_count;
}

bool memprof_get_record(const memprof_tracker_t *tracker, size_t index,
                        memprof_allocation_record_t *record)
{
    if (tracker == NULL || record == NULL || index >= tracker->record_count) {
        return false;
    }

    *record = tracker->records[index];
    return true;
}

bool memprof_get_heap_stats(const memprof_tracker_t *tracker,
                            memprof_heap_stats_t *stats)
{
    if (tracker == NULL || stats == NULL) {
        return false;
    }

    *stats = tracker->stats;
    return true;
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
    case MEMPROF_STATUS_OVERFLOW:
        return "statistics overflow";
    case MEMPROF_STATUS_INVALID_STATE:
        return "tracker state is inconsistent";
    }

    return "unknown status";
}
