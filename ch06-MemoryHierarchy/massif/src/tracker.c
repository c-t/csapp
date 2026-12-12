#include <stdint.h>
#include <stdlib.h>
#include <string.h>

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

static size_t find_context(const massif_tracker_t *tracker, const char *label)
{
    size_t index;

    for (index = 0; index < tracker->context_count; ++index) {
        if (strcmp(tracker->contexts[index].label, label) == 0) {
            return index;
        }
    }

    return tracker->context_count;
}

static char *copy_context_label(const char *label)
{
    size_t length = strlen(label);
    char *copy;

    if (length == SIZE_MAX) {
        return NULL;
    }

    copy = malloc(length + 1);
    if (copy != NULL) {
        memcpy(copy, label, length + 1);
    }
    return copy;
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
    bool contexts_match =
        tracker->context_capacity == 0
            ? tracker->contexts == NULL
            : tracker->contexts != NULL;
    bool snapshot_contexts_match =
        tracker->snapshot_context_capacity == 0
            ? tracker->snapshot_contexts == NULL
            : tracker->snapshot_contexts != NULL;
    size_t context_allocations = 0;
    size_t context_bytes = 0;
    size_t index;

    if (tracker->allocation_count > tracker->allocation_capacity ||
        tracker->stats.active_allocations != tracker->allocation_count ||
        !allocations_match ||
        tracker->context_count > tracker->context_capacity ||
        !contexts_match ||
        tracker->snapshot_count > tracker->snapshot_capacity ||
        !snapshots_match ||
        tracker->snapshot_context_count >
            tracker->snapshot_context_capacity ||
        !snapshot_contexts_match ||
        tracker->stats.current_bytes > tracker->stats.peak_bytes ||
        tracker->stats.current_bytes > tracker->interval_peak_bytes ||
        tracker->interval_peak_bytes > tracker->stats.peak_bytes) {
        return false;
    }

    for (index = 0; index < tracker->context_count; ++index) {
        const massif_context_record_t *context = &tracker->contexts[index];

        if (context->label == NULL ||
            context->active_allocations > SIZE_MAX - context_allocations ||
            context->current_bytes > SIZE_MAX - context_bytes) {
            return false;
        }
        context_allocations += context->active_allocations;
        context_bytes += context->current_bytes;
    }

    return context_allocations == tracker->stats.active_allocations &&
           context_bytes == tracker->stats.current_bytes;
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

static massif_status_t reserve_context(massif_tracker_t *tracker)
{
    massif_context_record_t *new_contexts;
    size_t new_capacity;

    if (tracker->context_count < tracker->context_capacity) {
        return MASSIF_STATUS_OK;
    }

    if (tracker->context_capacity == 0) {
        new_capacity = 8;
    } else {
        if (tracker->context_capacity > SIZE_MAX / 2) {
            return MASSIF_STATUS_OUT_OF_MEMORY;
        }
        new_capacity = tracker->context_capacity * 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(*tracker->contexts)) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    new_contexts = realloc(tracker->contexts,
                           new_capacity * sizeof(*tracker->contexts));
    if (new_contexts == NULL) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    tracker->contexts = new_contexts;
    tracker->context_capacity = new_capacity;
    return MASSIF_STATUS_OK;
}

static massif_status_t reserve_snapshot_contexts(massif_tracker_t *tracker,
                                                 size_t additional_count)
{
    massif_context_usage_t *new_contexts;
    size_t required_capacity;
    size_t new_capacity;

    if (additional_count > SIZE_MAX - tracker->snapshot_context_count) {
        return MASSIF_STATUS_OVERFLOW;
    }
    required_capacity = tracker->snapshot_context_count + additional_count;
    if (required_capacity <= tracker->snapshot_context_capacity) {
        return MASSIF_STATUS_OK;
    }

    new_capacity = tracker->snapshot_context_capacity;
    if (new_capacity == 0) {
        new_capacity = 8;
    }
    while (new_capacity < required_capacity) {
        if (new_capacity > SIZE_MAX / 2) {
            new_capacity = required_capacity;
            break;
        }
        new_capacity *= 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(*tracker->snapshot_contexts)) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    new_contexts = realloc(tracker->snapshot_contexts,
                           new_capacity * sizeof(*tracker->snapshot_contexts));
    if (new_contexts == NULL) {
        return MASSIF_STATUS_OUT_OF_MEMORY;
    }

    tracker->snapshot_contexts = new_contexts;
    tracker->snapshot_context_capacity = new_capacity;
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
    tracker->contexts = NULL;
    tracker->context_count = 0;
    tracker->context_capacity = 0;
    tracker->snapshots = NULL;
    tracker->snapshot_count = 0;
    tracker->snapshot_capacity = 0;
    tracker->interval_peak_bytes = 0;
    tracker->snapshot_contexts = NULL;
    tracker->snapshot_context_count = 0;
    tracker->snapshot_context_capacity = 0;
    return MASSIF_STATUS_OK;
}

void massif_tracker_destroy(massif_tracker_t *tracker)
{
    if (tracker == NULL) {
        return;
    }

    for (size_t index = 0; index < tracker->context_count; ++index) {
        free(tracker->contexts[index].label);
    }
    free(tracker->allocations);
    free(tracker->contexts);
    free(tracker->snapshots);
    free(tracker->snapshot_contexts);
    tracker->allocations = NULL;
    tracker->allocation_count = 0;
    tracker->allocation_capacity = 0;
    tracker->stats = (massif_heap_stats_t){0};
    tracker->contexts = NULL;
    tracker->context_count = 0;
    tracker->context_capacity = 0;
    tracker->snapshots = NULL;
    tracker->snapshot_count = 0;
    tracker->snapshot_capacity = 0;
    tracker->interval_peak_bytes = 0;
    tracker->snapshot_contexts = NULL;
    tracker->snapshot_context_count = 0;
    tracker->snapshot_context_capacity = 0;
}

massif_status_t massif_track_allocation(massif_tracker_t *tracker,
                                        void *address, size_t requested_bytes,
                                        const char *context_label)
{
    massif_status_t status;
    massif_context_record_t *context;
    char *label_copy = NULL;
    size_t context_index;
    bool new_context;

    if (tracker == NULL || address == NULL || context_label == NULL) {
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

    context_index = find_context(tracker, context_label);
    new_context = context_index == tracker->context_count;
    if (new_context) {
        if (tracker->context_count == SIZE_MAX) {
            return MASSIF_STATUS_OVERFLOW;
        }
        label_copy = copy_context_label(context_label);
        if (label_copy == NULL) {
            return MASSIF_STATUS_OUT_OF_MEMORY;
        }
        status = reserve_context(tracker);
        if (status != MASSIF_STATUS_OK) {
            free(label_copy);
            return status;
        }
    }

    context = new_context ? NULL : &tracker->contexts[context_index];
    if ((context != NULL &&
         (context->active_allocations == SIZE_MAX ||
          requested_bytes > SIZE_MAX - context->current_bytes))) {
        free(label_copy);
        return MASSIF_STATUS_OVERFLOW;
    }

    status = reserve_allocation(tracker);
    if (status != MASSIF_STATUS_OK) {
        free(label_copy);
        return status;
    }

    if (new_context) {
        tracker->contexts[context_index] = (massif_context_record_t){
            .label = label_copy,
        };
        ++tracker->context_count;
        context = &tracker->contexts[context_index];
    }
    tracker->allocations[tracker->allocation_count] =
        (massif_active_allocation_t){
            .address = address,
            .requested_bytes = requested_bytes,
            .context_index = context_index,
        };
    ++tracker->allocation_count;
    ++tracker->stats.active_allocations;
    tracker->stats.current_bytes += requested_bytes;
    ++context->active_allocations;
    context->current_bytes += requested_bytes;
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
    size_t context_index;
    size_t requested_bytes;
    massif_context_record_t *context;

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
    context_index = tracker->allocations[index].context_index;
    if (context_index >= tracker->context_count) {
        return MASSIF_STATUS_INVALID_STATE;
    }
    context = &tracker->contexts[context_index];
    if (requested_bytes > tracker->stats.current_bytes ||
        context->active_allocations == 0 ||
        requested_bytes > context->current_bytes) {
        return MASSIF_STATUS_INVALID_STATE;
    }

    last_index = tracker->allocation_count - 1;
    if (index != last_index) {
        tracker->allocations[index] = tracker->allocations[last_index];
    }
    --tracker->allocation_count;
    --tracker->stats.active_allocations;
    tracker->stats.current_bytes -= requested_bytes;
    --context->active_allocations;
    context->current_bytes -= requested_bytes;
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
    size_t active_context_count = 0;
    size_t context_index;

    if (tracker == NULL || snapshot == NULL) {
        return MASSIF_STATUS_INVALID_ARGUMENT;
    }
    if (!tracker_state_is_valid(tracker)) {
        return MASSIF_STATUS_INVALID_STATE;
    }
    if (tracker->snapshot_count == SIZE_MAX) {
        return MASSIF_STATUS_OVERFLOW;
    }

    for (context_index = 0; context_index < tracker->context_count;
         ++context_index) {
        if (tracker->contexts[context_index].active_allocations > 0) {
            ++active_context_count;
        }
    }

    status = reserve_snapshot(tracker);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }
    status = reserve_snapshot_contexts(tracker, active_context_count);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }

    new_snapshot = (massif_snapshot_t){
        .sequence = tracker->snapshot_count + 1,
        .active_allocations = tracker->stats.active_allocations,
        .current_bytes = tracker->stats.current_bytes,
        .lifetime_peak_bytes = tracker->stats.peak_bytes,
        .interval_peak_bytes = tracker->interval_peak_bytes,
        .context_offset = tracker->snapshot_context_count,
        .context_count = active_context_count,
    };
    for (context_index = 0; context_index < tracker->context_count;
         ++context_index) {
        const massif_context_record_t *context =
            &tracker->contexts[context_index];

        if (context->active_allocations == 0) {
            continue;
        }
        tracker->snapshot_contexts[tracker->snapshot_context_count] =
            (massif_context_usage_t){
                .label = context->label,
                .active_allocations = context->active_allocations,
                .current_bytes = context->current_bytes,
            };
        ++tracker->snapshot_context_count;
    }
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

bool massif_get_snapshot_context(const massif_tracker_t *tracker,
                                 size_t snapshot_index, size_t context_index,
                                 massif_context_usage_t *context)
{
    const massif_snapshot_t *snapshot;

    if (tracker == NULL || context == NULL ||
        !tracker_state_is_valid(tracker) ||
        snapshot_index >= tracker->snapshot_count) {
        return false;
    }

    snapshot = &tracker->snapshots[snapshot_index];
    if (context_index >= snapshot->context_count ||
        snapshot->context_offset > tracker->snapshot_context_count ||
        snapshot->context_count >
            tracker->snapshot_context_count - snapshot->context_offset) {
        return false;
    }

    *context =
        tracker->snapshot_contexts[snapshot->context_offset + context_index];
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
    case MASSIF_STATUS_IO_ERROR:
        return "report output error";
    }

    return "unknown status";
}
