#ifndef NUMALAB_H
#define NUMALAB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NUMALAB_SYSFS_NODE_DIRECTORY "/sys/devices/system/node"
#define NUMALAB_PROC_STATUS_PATH "/proc/self/status"

typedef enum {
    NUMALAB_STATUS_OK = 0,
    NUMALAB_STATUS_INVALID_ARGUMENT,
    NUMALAB_STATUS_NOT_SUPPORTED,
    NUMALAB_STATUS_SYSTEM_ERROR,
    NUMALAB_STATUS_OUT_OF_MEMORY,
    NUMALAB_STATUS_PARSE_ERROR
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
const char *numalab_status_string(numalab_status_t status);

#endif
