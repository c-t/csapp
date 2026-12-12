#ifndef NUMALAB_H
#define NUMALAB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define NUMALAB_SYSFS_NODE_DIRECTORY "/sys/devices/system/node"
#define NUMALAB_PROC_STATUS_PATH "/proc/self/status"
#define NUMALAB_VERSION "1.0"
#define NUMALAB_MAX_BUFFER_SIZE (256U * 1024U * 1024U)
#define NUMALAB_MAX_WORKLOAD_ITERATIONS 1000U
#define NUMALAB_MAX_WARMUP_TRIALS 10U
#define NUMALAB_MAX_MEASURED_TRIALS 100U
#define NUMALAB_MAX_TOTAL_TRANSFER_BYTES (UINT64_C(8) * 1024U * 1024U * 1024U)

typedef enum {
    NUMALAB_STATUS_OK = 0,
    NUMALAB_STATUS_INVALID_ARGUMENT,
    NUMALAB_STATUS_NOT_SUPPORTED,
    NUMALAB_STATUS_SYSTEM_ERROR,
    NUMALAB_STATUS_OUT_OF_MEMORY,
    NUMALAB_STATUS_PARSE_ERROR,
    NUMALAB_STATUS_PLACEMENT_MISMATCH
} numalab_status_t;

typedef struct {
    int error_code;
} numalab_error_t;

typedef struct {
    unsigned int node_id;
    unsigned int *cpu_ids;
    size_t cpu_count;
    unsigned int *allowed_cpu_ids;
    size_t allowed_cpu_count;
    uint64_t memory_total_bytes;
    bool has_memory_total;
    bool memory_allowed;
} numalab_node_t;

typedef struct {
    numalab_node_t *nodes;
    size_t node_count;
} numalab_topology_t;

typedef struct {
    void *saved_mask;
    size_t saved_mask_size;
} numalab_affinity_t;

typedef struct {
    void *address;
    size_t size;
    size_t mapped_size;
    size_t page_size;
    size_t page_count;
    unsigned int node_id;
    bool policy_applied;
    bool touched;
    bool placement_verified;
    bool placement_matches;
} numalab_buffer_t;

typedef struct {
    size_t page_count;
    size_t pages_on_requested_node;
    size_t pages_on_other_nodes;
    bool matches_requested_node;
} numalab_placement_t;

typedef struct {
    uint64_t bytes_read;
    uint64_t bytes_written;
    uint64_t checksum;
    size_t iterations;
} numalab_workload_result_t;

typedef struct {
    size_t warmup_count;
    size_t trial_count;
    size_t workload_iterations;
    size_t working_set_size;
    unsigned int node_id;
    bool placement_verified;
    bool placement_matches;
    uint64_t bytes_read_per_trial;
    uint64_t bytes_written_per_trial;
    uint64_t checksum;
    double trial_seconds[NUMALAB_MAX_MEASURED_TRIALS];
    double median_seconds;
    double throughput_bytes_per_second;
} numalab_benchmark_result_t;

typedef struct {
    unsigned int source_node_id;
    unsigned int local_node_id;
    unsigned int remote_node_id;
    double local_median_seconds;
    double remote_median_seconds;
    double local_throughput_bytes_per_second;
    double remote_throughput_bytes_per_second;
    double remote_to_local_throughput_ratio;
    double remote_throughput_change_percent;
    bool remote_throughput_higher;
} numalab_comparison_t;

typedef struct {
    numalab_status_t status;
    int error_code;
    bool node_id_known;
    unsigned int node_id;
    const numalab_benchmark_result_t *benchmark;
} numalab_report_case_t;

#define NUMALAB_AFFINITY_INITIALIZER {NULL, 0}

/*
 * topology must be zero-initialized and empty. The caller owns a successful
 * result and must release it with numalab_topology_destroy.
 */
numalab_status_t numalab_topology_discover(
    const char *sysfs_node_directory, const char *proc_status_path,
    numalab_topology_t *topology, numalab_error_t *error);
void numalab_topology_destroy(numalab_topology_t *topology);
bool numalab_topology_supports_remote_memory(
    const numalab_topology_t *topology);
/*
 * affinity must use NUMALAB_AFFINITY_INITIALIZER. Binding saves the calling
 * thread's original CPU set; restore it before reusing or discarding affinity.
 */
numalab_status_t numalab_affinity_bind_current_thread(
    unsigned int cpu_id, numalab_affinity_t *affinity,
    numalab_error_t *error);
numalab_status_t numalab_affinity_restore_current_thread(
    numalab_affinity_t *affinity, numalab_error_t *error);

/*
 * Request MPOL_BIND for a page-aligned mapped range. Apply before first touch;
 * this does not migrate pages already resident in the range.
 */
numalab_status_t numalab_memory_policy_bind_range(
    void *address, size_t length, unsigned int node_id,
    numalab_error_t *error);
/*
 * Buffers must be zero-initialized. Allocate enforces the fixed maximum
 * working-set size; bind before touching, then verify actual page locations.
 */
numalab_status_t numalab_buffer_allocate(size_t size,
                                         numalab_buffer_t *buffer,
                                         numalab_error_t *error);
numalab_status_t numalab_buffer_bind_node(numalab_buffer_t *buffer,
                                          unsigned int node_id,
                                          numalab_error_t *error);
numalab_status_t numalab_buffer_touch(numalab_buffer_t *buffer,
                                      numalab_error_t *error);
numalab_status_t numalab_buffer_verify_placement(
    numalab_buffer_t *buffer, numalab_placement_t *placement,
    numalab_error_t *error);
numalab_status_t numalab_buffer_run_streaming_workload(
    numalab_buffer_t *buffer, size_t iterations,
    numalab_workload_result_t *result, numalab_error_t *error);
/*
 * Requires a successful current placement verification. Warmups are untimed;
 * each measured trial times the same streaming workload with CLOCK_MONOTONIC.
 */
numalab_status_t numalab_buffer_benchmark(
    numalab_buffer_t *buffer, size_t warmup_count, size_t trial_count,
    size_t workload_iterations, numalab_benchmark_result_t *result,
    numalab_error_t *error);
/*
 * Compare only verified local and remote results with identical workloads.
 * The ratio is remote throughput divided by local throughput; no performance
 * outcome is assumed.
 */
numalab_status_t numalab_compare_local_remote(
    unsigned int source_node_id, const numalab_benchmark_result_t *local,
    const numalab_benchmark_result_t *remote,
    numalab_comparison_t *comparison, numalab_error_t *error);
/*
 * Print benchmark cases and a comparison when both verified results exist.
 * A failed or unavailable case is represented by status/error_code and a
 * NULL benchmark pointer; node_id_known may still identify its target.
 */
numalab_status_t numalab_report_benchmark(
    FILE *output, unsigned int source_cpu_id, unsigned int source_node_id,
    const numalab_report_case_t *local_case,
    const numalab_report_case_t *remote_case, numalab_error_t *error);
numalab_status_t numalab_buffer_destroy(numalab_buffer_t *buffer,
                                        numalab_error_t *error);
const char *numalab_status_string(numalab_status_t status);

#endif
