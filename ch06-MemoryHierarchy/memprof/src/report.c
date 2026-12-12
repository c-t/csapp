#include <inttypes.h>
#include <stdio.h>

#include "../include/memprof.h"

static memprof_status_t write_records(FILE *stream,
                                      const memprof_tracker_t *tracker)
{
    size_t index;

    if (fprintf(stream, "Allocation Records (%zu)\n", tracker->record_count) <
        0) {
        return MEMPROF_STATUS_IO_ERROR;
    }

    for (index = 0; index < tracker->record_count; ++index) {
        memprof_allocation_record_t record;

        if (!memprof_get_record(tracker, index, &record)) {
            return MEMPROF_STATUS_INVALID_STATE;
        }
        if (fprintf(stream, "#%zu 0x%" PRIxPTR " | %zu bytes | site=%s | %s\n",
                    record.sequence, record.address, record.size, record.site,
                    record.active ? "active" : "released") < 0) {
            return MEMPROF_STATUS_IO_ERROR;
        }
    }

    return MEMPROF_STATUS_OK;
}

static memprof_status_t write_heap_stats(FILE *stream,
                                         const memprof_tracker_t *tracker)
{
    memprof_heap_stats_t stats;

    if (!memprof_get_heap_stats(tracker, &stats)) {
        return MEMPROF_STATUS_INVALID_STATE;
    }
    if (fprintf(stream,
                "\nHeap Statistics\n"
                "Total allocations     : %zu\n"
                "Total releases        : %zu\n"
                "Total bytes requested : %zu\n"
                "Total bytes released  : %zu\n"
                "Active allocations    : %zu\n"
                "Active bytes          : %zu\n"
                "Peak active bytes     : %zu\n",
                stats.total_allocations, stats.total_releases,
                stats.total_bytes_requested, stats.total_bytes_released,
                stats.active_allocations, stats.active_bytes,
                stats.peak_active_bytes) < 0) {
        return MEMPROF_STATUS_IO_ERROR;
    }

    return MEMPROF_STATUS_OK;
}

static memprof_status_t write_site_stats(FILE *stream,
                                         const memprof_tracker_t *tracker)
{
    size_t index;
    memprof_site_stats_t largest_site;

    if (fprintf(stream, "\nAllocation Site Analysis\n") < 0) {
        return MEMPROF_STATUS_IO_ERROR;
    }

    for (index = 0; index < memprof_site_count(tracker); ++index) {
        memprof_site_stats_t stats;

        if (!memprof_get_site_stats(tracker, index, &stats)) {
            return MEMPROF_STATUS_INVALID_STATE;
        }
        if (fprintf(stream,
                    "%s | allocations=%zu active=%zu requested=%zu "
                    "active-bytes=%zu released-bytes=%zu\n",
                    stats.site, stats.allocation_count, stats.active_allocations,
                    stats.total_bytes_requested, stats.active_bytes,
                    stats.released_bytes) < 0) {
            return MEMPROF_STATUS_IO_ERROR;
        }
    }

    if (memprof_get_largest_active_site(tracker, &largest_site)) {
        if (fprintf(stream, "Largest active site: %s (%zu bytes)\n",
                    largest_site.site, largest_site.active_bytes) < 0) {
            return MEMPROF_STATUS_IO_ERROR;
        }
    } else if (fprintf(stream, "Largest active site: none\n") < 0) {
        return MEMPROF_STATUS_IO_ERROR;
    }

    return MEMPROF_STATUS_OK;
}

static memprof_status_t write_leaks(FILE *stream,
                                    const memprof_tracker_t *tracker)
{
    memprof_leak_summary_t summary;
    size_t index;

    if (!memprof_get_leak_summary(tracker, &summary)) {
        return MEMPROF_STATUS_INVALID_STATE;
    }
    if (fprintf(stream,
                "\nOutstanding Allocations (Potential Leaks)\n"
                "Count: %zu | Bytes: %zu\n",
                summary.outstanding_allocations, summary.outstanding_bytes) <
        0) {
        return MEMPROF_STATUS_IO_ERROR;
    }

    for (index = 0; index < summary.outstanding_allocations; ++index) {
        memprof_allocation_record_t record;

        if (!memprof_get_leak_record(tracker, index, &record)) {
            return MEMPROF_STATUS_INVALID_STATE;
        }
        if (fprintf(stream, "#%zu 0x%" PRIxPTR " | %zu bytes | site=%s\n",
                    record.sequence, record.address, record.size,
                    record.site) < 0) {
            return MEMPROF_STATUS_IO_ERROR;
        }
    }

    return MEMPROF_STATUS_OK;
}

static memprof_status_t write_snapshots(FILE *stream,
                                        const memprof_tracker_t *tracker)
{
    size_t index;

    if (fprintf(stream, "\nHeap Snapshots\n") < 0) {
        return MEMPROF_STATUS_IO_ERROR;
    }

    for (index = 0; index < memprof_snapshot_count(tracker); ++index) {
        memprof_snapshot_t snapshot;

        if (!memprof_get_snapshot(tracker, index, &snapshot)) {
            return MEMPROF_STATUS_INVALID_STATE;
        }
        if (fprintf(stream,
                    "#%zu | active=%zu allocations/%zu bytes | "
                    "new=%zu allocations/%zu bytes | interval-peak=%zu bytes | "
                    "lifetime-peak=%zu bytes\n",
                    snapshot.sequence, snapshot.stats.active_allocations,
                    snapshot.stats.active_bytes,
                    snapshot.allocations_since_previous,
                    snapshot.bytes_requested_since_previous,
                    snapshot.interval_peak_active_bytes,
                    snapshot.stats.peak_active_bytes) < 0) {
            return MEMPROF_STATUS_IO_ERROR;
        }
    }

    return MEMPROF_STATUS_OK;
}

memprof_status_t memprof_write_report(FILE *stream,
                                      const memprof_tracker_t *tracker)
{
    memprof_status_t status;

    if (stream == NULL || tracker == NULL) {
        return MEMPROF_STATUS_INVALID_ARGUMENT;
    }

    if (fprintf(stream, "MemProf Report\n==============\n") < 0) {
        return MEMPROF_STATUS_IO_ERROR;
    }

    status = write_records(stream, tracker);
    if (status != MEMPROF_STATUS_OK) {
        return status;
    }
    status = write_heap_stats(stream, tracker);
    if (status != MEMPROF_STATUS_OK) {
        return status;
    }
    status = write_site_stats(stream, tracker);
    if (status != MEMPROF_STATUS_OK) {
        return status;
    }
    status = write_leaks(stream, tracker);
    if (status != MEMPROF_STATUS_OK) {
        return status;
    }
    status = write_snapshots(stream, tracker);
    if (status != MEMPROF_STATUS_OK) {
        return status;
    }

    return ferror(stream) ? MEMPROF_STATUS_IO_ERROR : MEMPROF_STATUS_OK;
}
