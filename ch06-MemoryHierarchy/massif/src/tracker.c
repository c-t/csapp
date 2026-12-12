#include <stdint.h>
#include <stdlib.h>

#include "../include/massif.h"

static size_t find_active_address(const massif_tracker_t *tracker,
                                  const void *address)
{
    size_t index;

    for (index = 0; index < tracker->allocation_count; ++index) {
        if (tracker->allocations[index].address == address) {
            return index;
        }
    }

    return tracker->allocation_count;
}

static bool tracker_state_is_valid(const massif_tracker_t *tracker)
{
    bool allocations_match =
        tracker->allocation_capacity == 0
            ? tracker->allocations == NULL
            : tracker->allocations != NULL;
    bool snapshots_match =
        tracker->snapshot_capacity == 0
            ? tracker->snapshots == NULL
            : tracker->snapshots != NULL;

    return tracker->allocation_count <= tracker->allocation_capacity &&
           tracker->stats.active_allocations == tracker->allocation_count &&
           allocations_match &&
           tracker->snapshot_count <= tracker->snapshot_capacity &&
           snapshots_match &&
           tracker->stats.current_bytes <= tracker->stats.peak_bytes &&
           tracker->stats.current_bytes <= tracker->interval_peak_bytes &&
           tracker->interval_peak_bytes <= tracker->stats.peak_bytes;
}

static massif_status_t reserve_allocation(massif_tracker_t *tracker)
{
    massif_active_allocation_t *new_allocations;
    size_t new_capacity;

    if (tracker->allocation_count < tracker->allocation_capacity) {
        return MASSIF_STATUS_OK;
    }

    if (tracker->allocation_capacity == 0) {
        new_capacity = 8;
    } else {
        if (tracker->allocation_capacity > SIZE_MAX / 2) {
            return MASSIF_STATUS_OUT_OF_MEMORY;
        }
        new_capacity = tracker->allocation_capacity * 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(*tracker->allocations)) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    new_allocations = realloc(tracker->allocations,
                              new_capacity * sizeof(*tracker->allocations));
    if (new_allocations == NULL) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    tracker->allocations = new_allocations;
    tracker->allocation_capacity = new_capacity;
    return MASSIF_STATUS_OK;
}

static massif_status_t reserve_snapshot(massif_tracker_t *tracker)
{
    massif_snapshot_t *new_snapshots;
    size_t new_capacity;

    if (tracker->snapshot_count < tracker->snapshot_capacity) {
        return MASSIF_STATUS_OK;
    }

    if (tracker->snapshot_capacity == 0) {
        new_capacity = 8;
    } else {
        if (tracker->snapshot_capacity > SIZE_MAX / 2) {
            return MASSIF_STATUS_OUT_OF_MEMORY;
        }
        new_capacity = tracker->snapshot_capacity * 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(*tracker->snapshots)) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    new_snapshots = realloc(tracker->snapshots,
                            new_capacity * sizeof(*tracker->snapshots));
    if (new_snapshots == NULL) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    tracker->snapshots = new_snapshots;
    tracker->snapshot_capacity = new_capacity;
    return MASSIF_STATUS_OK;
}

massif_status_t massif_tracker_init(massif_tracker_t *tracker)
{
    if (tracker == NULL) {
        return MASSIF_STATUS_INVALID_ARGUMENT;
    }

    tracker->allocations = NULL;
    tracker->allocation_count = 0;
    tracker->allocation_capacity = 0;
    tracker->stats = (massif_heap_stats_t){0};
    tracker->snapshots = NULL;
    tracker->snapshot_count = 0;
    tracker->snapshot_capacity = 0;
    tracker->interval_peak_bytes = 0;
    return MASSIF_STATUS_OK;
}

void massif_tracker_destroy(massif_tracker_t *tracker)
{
    if (tracker == NULL) {
        return;
    }

    free(tracker->allocations);
    free(tracker->snapshots);
    tracker->allocations = NULL;
    tracker->allocation_count = 0;
    tracker->allocation_capacity = 0;
    tracker->stats = (massif_heap_stats_t){0};
    tracker->snapshots = NULL;
    tracker->snapshot_count = 0;
    tracker->snapshot_capacity = 0;
    tracker->interval_peak_bytes = 0;
}

massif_status_t massif_track_allocation(massif_tracker_t *tracker,
                                        void *address, size_t requested_bytes)
{
    massif_status_t status;

    if (tracker == NULL || address == NULL) {
        return MASSIF_STATUS_INVALID_ARGUMENT;
    }
    if (!tracker_state_is_valid(tracker)) {
        return MASSIF_STATUS_INVALID_STATE;
    }
    if (find_active_address(tracker, address) != tracker->allocation_count) {
        return MASSIF_STATUS_DUPLICATE_ADDRESS;
    }
    if (tracker->stats.active_allocations == SIZE_MAX ||
        requested_bytes > SIZE_MAX - tracker->stats.current_bytes) {
        return MASSIF_STATUS_OVERFLOW;
    }

    status = reserve_allocation(tracker);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }

    tracker->allocations[tracker->allocation_count] =
        (massif_active_allocation_t){
            .address = address,
            .requested_bytes = requested_bytes,
        };
    ++tracker->allocation_count;
    ++tracker->stats.active_allocations;
    tracker->stats.current_bytes += requested_bytes;
    if (tracker->stats.current_bytes > tracker->stats.peak_bytes) {
        tracker->stats.peak_bytes = tracker->stats.current_bytes;
    }
    if (tracker->stats.current_bytes > tracker->interval_peak_bytes) {
        tracker->interval_peak_bytes = tracker->stats.current_bytes;
    }
    return MASSIF_STATUS_OK;
}

massif_status_t massif_track_release(massif_tracker_t *tracker, void *address)
{
    size_t index;
    size_t last_index;
    size_t requested_bytes;

    if (tracker == NULL || address == NULL) {
        return MASSIF_STATUS_INVALID_ARGUMENT;
    }
    if (!tracker_state_is_valid(tracker)) {
        return MASSIF_STATUS_INVALID_STATE;
    }

    index = find_active_address(tracker, address);
    if (index == tracker->allocation_count) {
        return MASSIF_STATUS_ADDRESS_NOT_TRACKED;
    }
    if (tracker->allocation_count == 0 ||
        tracker->stats.active_allocations == 0) {
        return MASSIF_STATUS_INVALID_STATE;
    }

    requested_bytes = tracker->allocations[index].requested_bytes;
    if (requested_bytes > tracker->stats.current_bytes) {
        return MASSIF_STATUS_INVALID_STATE;
    }

    last_index = tracker->allocation_count - 1;
    if (index != last_index) {
        tracker->allocations[index] = tracker->allocations[last_index];
    }
    --tracker->allocation_count;
    --tracker->stats.active_allocations;
    tracker->stats.current_bytes -= requested_bytes;
    return MASSIF_STATUS_OK;
}

bool massif_is_tracked(const massif_tracker_t *tracker, const void *address)
{
    return tracker != NULL && address != NULL &&
           tracker_state_is_valid(tracker) &&
           find_active_address(tracker, address) != tracker->allocation_count;
}

bool massif_get_heap_stats(const massif_tracker_t *tracker,
                           massif_heap_stats_t *stats)
{
    if (tracker == NULL || stats == NULL || !tracker_state_is_valid(tracker)) {
        return false;
    }

    *stats = tracker->stats;
    return true;
}

massif_status_t massif_take_snapshot(massif_tracker_t *tracker,
                                     massif_snapshot_t *snapshot)
{
    massif_snapshot_t new_snapshot;
    massif_status_t status;

    if (tracker == NULL || snapshot == NULL) {
        return MASSIF_STATUS_INVALID_ARGUMENT;
    }
    if (!tracker_state_is_valid(tracker)) {
        return MASSIF_STATUS_INVALID_STATE;
    }
    if (tracker->snapshot_count == SIZE_MAX) {
        return MASSIF_STATUS_OVERFLOW;
    }

    status = reserve_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }

    new_snapshot = (massif_snapshot_t){
        .sequence = tracker->snapshot_count + 1,
        .active_allocations = tracker->stats.active_allocations,
        .current_bytes = tracker->stats.current_bytes,
        .lifetime_peak_bytes = tracker->stats.peak_bytes,
        .interval_peak_bytes = tracker->interval_peak_bytes,
    };
    tracker->snapshots[tracker->snapshot_count] = new_snapshot;
    ++tracker->snapshot_count;
    tracker->interval_peak_bytes = tracker->stats.current_bytes;
    *snapshot = new_snapshot;
    return MASSIF_STATUS_OK;
}

size_t massif_snapshot_count(const massif_tracker_t *tracker)
{
    return tracker != NULL && tracker_state_is_valid(tracker)
               ? tracker->snapshot_count
               : 0;
}

bool massif_get_snapshot(const massif_tracker_t *tracker, size_t index,
                         massif_snapshot_t *snapshot)
{
    if (tracker == NULL || snapshot == NULL ||
        !tracker_state_is_valid(tracker) || index >= tracker->snapshot_count) {
        return false;
    }

    *snapshot = tracker->snapshots[index];
    return true;
}

const char *massif_status_string(massif_status_t status)
{
    switch (status) {
    case MASSIF_STATUS_OK:
        return "success";
    case MASSIF_STATUS_INVALID_ARGUMENT:
        return "invalid argument";
    case MASSIF_STATUS_DUPLICATE_ADDRESS:
        return "address already tracked";
    case MASSIF_STATUS_ADDRESS_NOT_TRACKED:
        return "address not tracked";
    case MASSIF_STATUS_OUT_OF_MEMORY:
        return "out of memory";
    case MASSIF_STATUS_OVERFLOW:
        return "heap statistics overflow";
    case MASSIF_STATUS_INVALID_STATE:
        return "tracker state is inconsistent";
    }

    return "unknown status";
}
