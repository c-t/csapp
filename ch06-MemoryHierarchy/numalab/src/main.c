#include <stdio.h>
#include <stdlib.h>

#include "../include/numalab.h"

static void print_cpu_ids(const char *label, const unsigned int *cpu_ids,
                          size_t cpu_count)
{
    size_t index;

    printf("  %s:", label);
    if (cpu_count == 0) {
        puts(" none");
        return;
    }
    for (index = 0; index < cpu_count; ++index) {
        printf("%s%u", index == 0 ? " " : ",", cpu_ids[index]);
    }
    putchar('\n');
}

int main(void)
{
    numalab_topology_t topology = {0};
    numalab_error_t error;
    numalab_status_t status;
    size_t index;

    status = numalab_topology_discover(NUMALAB_SYSFS_NODE_DIRECTORY,
                                       NUMALAB_PROC_STATUS_PATH, &topology,
                                       &error);
    if (status != NUMALAB_STATUS_OK) {
        fprintf(stderr, "Unable to discover NUMA topology: %s",
                numalab_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (code %d)", error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    puts("NUMALab - NUMA topology discovery");
    printf("Online NUMA nodes: %zu\n", topology.node_count);
    for (index = 0; index < topology.node_count; ++index) {
        const numalab_node_t *node = &topology.nodes[index];

        printf("Node %u\n", node->node_id);
        print_cpu_ids("online CPUs", node->cpu_ids, node->cpu_count);
        print_cpu_ids("allowed CPUs", node->allowed_cpu_ids,
                      node->allowed_cpu_count);
        if (node->has_memory_total) {
            printf("  Memory total: %llu MiB\n",
                   (unsigned long long)(node->memory_total_bytes /
                                        (UINT64_C(1024) * UINT64_C(1024))));
        } else {
            puts("  Memory total: unavailable");
        }
        printf("  Memory allowed to process: %s\n",
               node->memory_allowed ? "yes" : "no");
    }
    printf("Remote memory candidate: %s\n",
           numalab_topology_supports_remote_memory(&topology) ? "yes" : "no");
    if (!numalab_topology_supports_remote_memory(&topology)) {
        puts("A remote benchmark requires another allowed node with memory.");
    }

    numalab_topology_destroy(&topology);
    return EXIT_SUCCESS;
}
