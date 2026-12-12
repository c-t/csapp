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

static size_t find_site(const memprof_tracker_t *tracker, const char *site)
{
    size_t index;

    for (index = 0; index < tracker->site_count; ++index) {
        if (strcmp(tracker->sites[index].site, site) == 0) {
            return index;
        }
    }

    return tracker->site_count;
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

static memprof_status_t reserve_site(memprof_tracker_t *tracker)
{
    memprof_site_stats_t *new_sites;
    size_t new_capacity;

    if (tracker->site_count < tracker->site_capacity) {
        return MEMPROF_STATUS_OK;
    }

    if (tracker->site_capacity == 0) {
        new_capacity = 8;
    } else {
        if (tracker->site_capacity > SIZE_MAX / 2) {
            return MEMPROF_STATUS_OUT_OF_MEMORY;
        }
        new_capacity = tracker->site_capacity * 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(*tracker->sites)) {
        return MEMPROF_STATUS_OUT_OF_MEMORY;
    }

    new_sites = realloc(tracker->sites, new_capacity * sizeof(*tracker->sites));
    if (new_sites == NULL) {
        return MEMPROF_STATUS_OUT_OF_MEMORY;
    }

    tracker->sites = new_sites;
    tracker->site_capacity = new_capacity;
    return MEMPROF_STATUS_OK;
}

static memprof_status_t reserve_snapshot(memprof_tracker_t *tracker)
{
    memprof_snapshot_t *new_snapshots;
    size_t new_capacity;

    if (tracker->snapshot_count < tracker->snapshot_capacity) {
        return MEMPROF_STATUS_OK;
    }

    if (tracker->snapshot_capacity == 0) {
        new_capacity = 8;
    } else {
        if (tracker->snapshot_capacity > SIZE_MAX / 2) {
            return MEMPROF_STATUS_OUT_OF_MEMORY;
        }
        new_capacity = tracker->snapshot_capacity * 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(*tracker->snapshots)) {
        return MEMPROF_STATUS_OUT_OF_MEMORY;
    }

    new_snapshots = realloc(tracker->snapshots,
                            new_capacity * sizeof(*tracker->snapshots));
    if (new_snapshots == NULL) {
        return MEMPROF_STATUS_OUT_OF_MEMORY;
    }

    tracker->snapshots = new_snapshots;
    tracker->snapshot_capacity = new_capacity;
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
    tracker->sites = NULL;
    tracker->site_count = 0;
    tracker->site_capacity = 0;
    tracker->snapshots = NULL;
    tracker->snapshot_count = 0;
    tracker->snapshot_capacity = 0;
    tracker->interval_peak_active_bytes = 0;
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
    free(tracker->sites);
    free(tracker->snapshots);
    tracker->records = NULL;
    tracker->record_count = 0;
    tracker->record_capacity = 0;
    tracker->stats = (memprof_heap_stats_t){0};
    tracker->sites = NULL;
    tracker->site_count = 0;
    tracker->site_capacity = 0;
    tracker->snapshots = NULL;
    tracker->snapshot_count = 0;
    tracker->snapshot_capacity = 0;
    tracker->interval_peak_active_bytes = 0;
}

memprof_status_t memprof_track_allocation(memprof_tracker_t *tracker,
                                          void *address, size_t size,
                                          const char *site)
{
    memprof_status_t status;
    uintptr_t address_value;
    char *site_copy;
    size_t site_index;
    bool new_site;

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

    site_index = find_site(tracker, site);
    new_site = site_index == tracker->site_count;
    if (new_site) {
        if (tracker->site_count == SIZE_MAX) {
            return MEMPROF_STATUS_OVERFLOW;
        }
        status = reserve_site(tracker);
        if (status != MEMPROF_STATUS_OK) {
            return status;
        }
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
    if (new_site) {
        tracker->sites[site_index] = (memprof_site_stats_t){
            .site = site_copy,
        };
        ++tracker->site_count;
    }
    ++tracker->sites[site_index].allocation_count;
    ++tracker->sites[site_index].active_allocations;
    tracker->sites[site_index].total_bytes_requested += size;
    tracker->sites[site_index].active_bytes += size;
    ++tracker->stats.total_allocations;
    ++tracker->stats.active_allocations;
    tracker->stats.total_bytes_requested += size;
    tracker->stats.active_bytes += size;
    if (tracker->stats.active_bytes > tracker->stats.peak_active_bytes) {
        tracker->stats.peak_active_bytes = tracker->stats.active_bytes;
    }
    if (tracker->stats.active_bytes > tracker->interval_peak_active_bytes) {
        tracker->interval_peak_active_bytes = tracker->stats.active_bytes;
    }
    return MEMPROF_STATUS_OK;
}

memprof_status_t memprof_track_release(memprof_tracker_t *tracker,
                                       void *address)
{
    size_t index;
    size_t site_index;

    if (tracker == NULL || address == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }

    index = find_active_address(tracker, (uintptr_t)address);
    if (index == tracker->record_count) {
        return MEMPROF_STATUS_ADDRESS_NOT_TRACKED;
    }

    site_index = find_site(tracker, tracker->records[index].site);
    if (site_index == tracker->site_count) {
        return MEMPROF_STATUS_INVALID_STATE;
    }
    if (tracker->stats.total_releases == SIZE_MAX ||
        tracker->records[index].size >
            SIZE_MAX - tracker->stats.total_bytes_released) {
        return MEMPROF_STATUS_OVERFLOW;
    }
    if (tracker->stats.active_allocations == 0 ||
        tracker->stats.active_bytes < tracker->records[index].size ||
        tracker->stats.active_allocations > tracker->stats.total_allocations ||
        tracker->sites[site_index].active_allocations == 0 ||
        tracker->sites[site_index].active_bytes < tracker->records[index].size) {
        return MEMPROF_STATUS_INVALID_STATE;
    }

    tracker->records[index].active = false;
    --tracker->sites[site_index].active_allocations;
    tracker->sites[site_index].active_bytes -= tracker->records[index].size;
    tracker->sites[site_index].released_bytes += tracker->records[index].size;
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

size_t memprof_site_count(const memprof_tracker_t *tracker)
{
    return tracker == NULL ? 0 : tracker->site_count;
}

bool memprof_get_site_stats(const memprof_tracker_t *tracker, size_t index,
                            memprof_site_stats_t *stats)
{
    if (tracker == NULL || stats == NULL || index >= tracker->site_count) {
        return false;
    }

    *stats = tracker->sites[index];
    return true;
}

bool memprof_get_largest_active_site(const memprof_tracker_t *tracker,
                                     memprof_site_stats_t *stats)
{
    size_t index;
    size_t largest_index = 0;
    bool found = false;

    if (tracker == NULL || stats == NULL) {
        return false;
    }

    for (index = 0; index < tracker->site_count; ++index) {
        if (tracker->sites[index].active_allocations > 0 &&
            (!found || tracker->sites[index].active_bytes >
                           tracker->sites[largest_index].active_bytes)) {
            largest_index = index;
            found = true;
        }
    }

    if (!found) {
        return false;
    }

    *stats = tracker->sites[largest_index];
    return true;
}

bool memprof_get_leak_summary(const memprof_tracker_t *tracker,
                              memprof_leak_summary_t *summary)
{
    if (tracker == NULL || summary == NULL) {
        return false;
    }

    summary->outstanding_allocations = tracker->stats.active_allocations;
    summary->outstanding_bytes = tracker->stats.active_bytes;
    return true;
}

bool memprof_get_leak_record(const memprof_tracker_t *tracker, size_t index,
                             memprof_allocation_record_t *record)
{
    size_t record_index;
    size_t leak_index = 0;

    if (tracker == NULL || record == NULL) {
        return false;
    }

    for (record_index = 0; record_index < tracker->record_count;
         ++record_index) {
        if (!tracker->records[record_index].active) {
            continue;
        }
        if (leak_index == index) {
            *record = tracker->records[record_index];
            return true;
        }
        ++leak_index;
    }

    return false;
}

memprof_status_t memprof_take_snapshot(memprof_tracker_t *tracker,
                                       memprof_snapshot_t *snapshot)
{
    memprof_snapshot_t new_snapshot;
    memprof_status_t status;

    if (tracker == NULL || snapshot == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }
    if (tracker->snapshot_count == SIZE_MAX) {
        return MEMPROF_STATUS_OVERFLOW;
    }

    status = reserve_snapshot(tracker);
    if (status != MEMPROF_STATUS_OK) {
        return status;
    }

    new_snapshot.sequence = tracker->snapshot_count + 1;
    new_snapshot.stats = tracker->stats;
    new_snapshot.allocations_since_previous =
        tracker->stats.total_allocations;
    new_snapshot.bytes_requested_since_previous =
        tracker->stats.total_bytes_requested;
    if (tracker->snapshot_count > 0) {
        const memprof_snapshot_t *previous =
            &tracker->snapshots[tracker->snapshot_count - 1];

        new_snapshot.allocations_since_previous -=
            previous->stats.total_allocations;
        new_snapshot.bytes_requested_since_previous -=
            previous->stats.total_bytes_requested;
    }
    new_snapshot.interval_peak_active_bytes =
        tracker->interval_peak_active_bytes;

    tracker->snapshots[tracker->snapshot_count] = new_snapshot;
    ++tracker->snapshot_count;
    tracker->interval_peak_active_bytes = tracker->stats.active_bytes;
    *snapshot = new_snapshot;
    return MEMPROF_STATUS_OK;
}

size_t memprof_snapshot_count(const memprof_tracker_t *tracker)
{
    return tracker == NULL ? 0 : tracker->snapshot_count;
}

bool memprof_get_snapshot(const memprof_tracker_t *tracker, size_t index,
                          memprof_snapshot_t *snapshot)
{
    if (tracker == NULL || snapshot == NULL ||
        index >= tracker->snapshot_count) {
        return false;
    }

    *snapshot = tracker->snapshots[index];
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
    case MEMPROF_STATUS_IO_ERROR:
        return "report output error";
    }

    return "unknown status";
}
