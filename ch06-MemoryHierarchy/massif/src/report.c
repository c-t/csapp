#include <stdarg.h>
#include <stdint.h>

#include "../include/massif.h"

#define MASSIF_GRAPH_WIDTH 40U

static massif_status_t report_printf(FILE *stream, const char *format, ...)
{
    int result;
    va_list arguments;

    va_start(arguments, format);
    result = vfprintf(stream, format, arguments);
    va_end(arguments);
    if (result < 0 || ferror(stream)) {
        return MASSIF_STATUS_IO_ERROR;
    }

    return MASSIF_STATUS_OK;
}

static massif_status_t report_character(FILE *stream, int character)
{
    if (fputc(character, stream) == EOF || ferror(stream)) {
        return MASSIF_STATUS_IO_ERROR;
    }
    return MASSIF_STATUS_OK;
}

static massif_status_t report_context_label(FILE *stream, const char *label)
{
    const unsigned char *cursor = (const unsigned char *)label;
    massif_status_t status;

    status = report_character(stream, '"');
    if (status != MASSIF_STATUS_OK) {
        return status;
    }

    while (*cursor != '\0') {
        if (*cursor == '\\' || *cursor == '"') {
            status = report_character(stream, '\\');
            if (status != MASSIF_STATUS_OK) {
                return status;
            }
            status = report_character(stream, *cursor);
        } else if (*cursor == '\n') {
            status = report_printf(stream, "\\n");
        } else if (*cursor == '\r') {
            status = report_printf(stream, "\\r");
        } else if (*cursor == '\t') {
            status = report_printf(stream, "\\t");
        } else if (*cursor < 0x20 || *cursor == 0x7f) {
            status = report_printf(stream, "\\x%02X", (unsigned int)*cursor);
        } else {
            status = report_character(stream, *cursor);
        }
        if (status != MASSIF_STATUS_OK) {
            return status;
        }
        ++cursor;
    }

    return report_character(stream, '"');
}

static size_t graph_bar_length(size_t current_bytes, size_t peak_bytes)
{
    size_t bar_length = 0;
    size_t quotient;
    size_t remainder;
    size_t column;

    if (peak_bytes == 0) {
        return 0;
    }

    quotient = peak_bytes / MASSIF_GRAPH_WIDTH;
    remainder = peak_bytes % MASSIF_GRAPH_WIDTH;
    for (column = 1; column <= MASSIF_GRAPH_WIDTH; ++column) {
        size_t threshold =
            quotient * column +
            (remainder * column + MASSIF_GRAPH_WIDTH - 1) /
                MASSIF_GRAPH_WIDTH;

        if (current_bytes < threshold) {
            break;
        }
        ++bar_length;
    }
    return bar_length;
}

static bool snapshot_is_consistent(const massif_tracker_t *tracker,
                                   const massif_heap_stats_t *stats,
                                   size_t index,
                                   const massif_snapshot_t *snapshot)
{
    size_t context_allocations = 0;
    size_t context_bytes = 0;
    size_t context_index;

    if (snapshot->sequence != index + 1 ||
        snapshot->current_bytes > snapshot->lifetime_peak_bytes ||
        snapshot->interval_peak_bytes < snapshot->current_bytes ||
        snapshot->interval_peak_bytes > snapshot->lifetime_peak_bytes ||
        snapshot->lifetime_peak_bytes > stats->peak_bytes ||
        snapshot->context_offset > tracker->snapshot_context_count ||
        snapshot->context_count >
            tracker->snapshot_context_count - snapshot->context_offset) {
        return false;
    }

    for (context_index = 0; context_index < snapshot->context_count;
         ++context_index) {
        massif_context_usage_t context;

        if (!massif_get_snapshot_context(tracker, index, context_index,
                                         &context) ||
            context.label == NULL ||
            context.active_allocations >
                SIZE_MAX - context_allocations ||
            context.current_bytes > SIZE_MAX - context_bytes) {
            return false;
        }
        context_allocations += context.active_allocations;
        context_bytes += context.current_bytes;
    }

    return context_allocations == snapshot->active_allocations &&
           context_bytes == snapshot->current_bytes;
}

static massif_status_t report_snapshot(FILE *stream,
                                       const massif_tracker_t *tracker,
                                       const massif_snapshot_t *snapshot,
                                       size_t snapshot_index,
                                       size_t peak_bytes)
{
    massif_status_t status;
    size_t bar_length;
    size_t column;
    size_t context_index;

    status = report_printf(stream, "  #%zu [", snapshot->sequence);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }
    bar_length = graph_bar_length(snapshot->current_bytes, peak_bytes);
    for (column = 0; column < bar_length; ++column) {
        status = report_character(stream, '#');
        if (status != MASSIF_STATUS_OK) {
            return status;
        }
    }
    status = report_printf(stream, "] %zu bytes\n", snapshot->current_bytes);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }

    status = report_printf(
        stream,
        "     %zu active allocation%s; interval peak %zu bytes; "
        "lifetime peak %zu bytes\n",
        snapshot->active_allocations,
        snapshot->active_allocations == 1 ? "" : "s",
        snapshot->interval_peak_bytes,
        snapshot->lifetime_peak_bytes);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }

    if (snapshot->context_count == 0) {
        return report_printf(stream, "     Contexts: none\n");
    }

    for (context_index = 0; context_index < snapshot->context_count;
         ++context_index) {
        massif_context_usage_t context;

        if (!massif_get_snapshot_context(tracker, snapshot_index,
                                         context_index, &context)) {
            return MASSIF_STATUS_INVALID_STATE;
        }
        status = report_printf(stream, "     Context ");
        if (status != MASSIF_STATUS_OK) {
            return status;
        }
        status = report_context_label(stream, context.label);
        if (status != MASSIF_STATUS_OK) {
            return status;
        }
        status = report_printf(stream, ": %zu active allocation%s, %zu bytes\n",
                               context.active_allocations,
                               context.active_allocations == 1 ? "" : "s",
                               context.current_bytes);
        if (status != MASSIF_STATUS_OK) {
            return status;
        }
    }

    return MASSIF_STATUS_OK;
}

massif_status_t massif_write_report(FILE *stream,
                                    const massif_tracker_t *tracker)
{
    massif_heap_stats_t stats;
    massif_status_t status;
    size_t snapshot_count;
    size_t index;

    if (stream == NULL || tracker == NULL) {
        return MASSIF_STATUS_INVALID_ARGUMENT;
    }
    if (ferror(stream)) {
        return MASSIF_STATUS_IO_ERROR;
    }
    if (!massif_get_heap_stats(tracker, &stats)) {
        return MASSIF_STATUS_INVALID_STATE;
    }

    snapshot_count = massif_snapshot_count(tracker);
    for (index = 0; index < snapshot_count; ++index) {
        massif_snapshot_t snapshot;

        if (!massif_get_snapshot(tracker, index, &snapshot) ||
            !snapshot_is_consistent(tracker, &stats, index, &snapshot)) {
            return MASSIF_STATUS_INVALID_STATE;
        }
    }

    status = report_printf(stream, "Massif Heap Usage Report\n");
    if (status != MASSIF_STATUS_OK) {
        return status;
    }
    status = report_printf(stream, "========================\n");
    if (status != MASSIF_STATUS_OK) {
        return status;
    }
    status = report_printf(stream,
                           "Current heap usage: %zu bytes in %zu active "
                           "allocation%s\n"
                           "Lifetime peak usage: %zu bytes\n"
                           "Snapshots: %zu\n",
                           stats.current_bytes, stats.active_allocations,
                           stats.active_allocations == 1 ? "" : "s",
                           stats.peak_bytes, snapshot_count);
    if (status != MASSIF_STATUS_OK) {
        return status;
    }

    if (snapshot_count == 0) {
        status = report_printf(stream, "No snapshots recorded.\n");
        if (status != MASSIF_STATUS_OK) {
            return status;
        }
    } else {
        status = report_printf(
            stream,
            "\nTimeline (current bytes; # scaled to lifetime peak %zu bytes):\n",
            stats.peak_bytes);
        if (status != MASSIF_STATUS_OK) {
            return status;
        }
        for (index = 0; index < snapshot_count; ++index) {
            massif_snapshot_t snapshot;

            if (!massif_get_snapshot(tracker, index, &snapshot)) {
                return MASSIF_STATUS_INVALID_STATE;
            }
            status = report_snapshot(stream, tracker, &snapshot, index,
                                     stats.peak_bytes);
            if (status != MASSIF_STATUS_OK) {
                return status;
            }
        }
    }

    if (fflush(stream) != 0 || ferror(stream)) {
        return MASSIF_STATUS_IO_ERROR;
    }
    return MASSIF_STATUS_OK;
}
