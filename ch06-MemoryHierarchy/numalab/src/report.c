#include "../include/numalab.h"

#include <errno.h>
#include <string.h>

static numalab_status_t fail(numalab_status_t status, numalab_error_t *error,
                             int error_code)
{
    if (error != NULL) {
        error->error_code = error_code;
    }
    return status;
}

static bool report_case_is_valid(const numalab_report_case_t *report_case)
{
    if (report_case->status == NUMALAB_STATUS_OK) {
        return report_case->benchmark != NULL &&
               report_case->benchmark->placement_verified &&
               report_case->benchmark->placement_matches &&
               report_case->benchmark->working_set_size != 0 &&
               report_case->benchmark->trial_count != 0 &&
               (!report_case->node_id_known ||
                report_case->node_id == report_case->benchmark->node_id);
    }
    return report_case->benchmark == NULL;
}

static void print_case(FILE *output, const char *label,
                       const numalab_report_case_t *report_case)
{
    const numalab_benchmark_result_t *benchmark = report_case->benchmark;

    fprintf(output, "%s case:\n", label);
    if (report_case->status != NUMALAB_STATUS_OK) {
        if (report_case->node_id_known) {
            fprintf(output, "  Requested memory node: %u\n",
                    report_case->node_id);
        }
        fprintf(output, "  Status: unavailable (%s",
                numalab_status_string(report_case->status));
        if (report_case->error_code != 0) {
            fprintf(output, ", error %d", report_case->error_code);
        }
        fputs(")\n", output);
        return;
    }

    fprintf(output, "  Status: measured\n");
    fprintf(output, "  Verified memory node: %u\n", benchmark->node_id);
    fprintf(output, "  Placement: verified on requested node\n");
    fprintf(output, "  Working set: %zu bytes\n",
            benchmark->working_set_size);
    fprintf(output,
            "  Trials: %zu warmups, %zu measured, %zu workload iterations\n",
            benchmark->warmup_count, benchmark->trial_count,
            benchmark->workload_iterations);
    fprintf(output, "  Median: %.9f seconds\n", benchmark->median_seconds);
    fprintf(output, "  Throughput: %.2f MiB/s\n",
            benchmark->throughput_bytes_per_second /
                (1024.0 * 1024.0));
    fprintf(output, "  Bytes per trial: %llu read, %llu written\n",
            (unsigned long long)benchmark->bytes_read_per_trial,
            (unsigned long long)benchmark->bytes_written_per_trial);
    fprintf(output, "  Checksum: %llu\n",
            (unsigned long long)benchmark->checksum);
}

numalab_status_t numalab_report_benchmark(
    FILE *output, unsigned int source_cpu_id, unsigned int source_node_id,
    const numalab_report_case_t *local_case,
    const numalab_report_case_t *remote_case, numalab_error_t *error)
{
    numalab_comparison_t comparison;
    numalab_status_t status;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (output == NULL || local_case == NULL || remote_case == NULL ||
        !report_case_is_valid(local_case) ||
        !report_case_is_valid(remote_case)) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    fprintf(output, "NUMALab benchmark report\n");
    fprintf(output, "Source CPU: %u (NUMA node %u)\n", source_cpu_id,
            source_node_id);
    print_case(output, "Local", local_case);
    print_case(output, "Remote", remote_case);

    if (local_case->status != NUMALAB_STATUS_OK ||
        remote_case->status != NUMALAB_STATUS_OK) {
        fputs("Comparison: unavailable; both verified cases are required.\n",
              output);
    } else {
        status = numalab_compare_local_remote(
            source_node_id, local_case->benchmark, remote_case->benchmark,
            &comparison, error);
        if (status != NUMALAB_STATUS_OK) {
            fprintf(output, "Comparison: unavailable (%s",
                    numalab_status_string(status));
            if (error != NULL && error->error_code != 0) {
                fprintf(output, ", error %d", error->error_code);
            }
            fputs(")\n", output);
        } else {
            fprintf(output, "Comparison:\n");
            fprintf(output, "  Remote/local throughput ratio: %.3fx\n",
                    comparison.remote_to_local_throughput_ratio);
            fprintf(output, "  Remote throughput change: %+.2f%%\n",
                    comparison.remote_throughput_change_percent);
            if (comparison.remote_to_local_throughput_ratio == 1.0) {
                fputs("  Observation: throughputs are equal.\n", output);
            } else if (comparison.remote_throughput_higher) {
                fputs("  Observation: remote throughput was higher.\n",
                      output);
            } else {
                fputs("  Observation: local throughput was higher.\n",
                      output);
            }
        }
    }

    errno = 0;
    if (fflush(output) != 0 || ferror(output)) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error,
                    errno != 0 ? errno : EIO);
    }
    if (error != NULL) {
        error->error_code = 0;
    }
    return NUMALAB_STATUS_OK;
}
