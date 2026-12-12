#include "../include/numalab.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t size;
    size_t iterations;
    size_t warmups;
    size_t trials;
    bool cpu_is_set;
    unsigned int cpu_id;
    bool remote_node_is_set;
    unsigned int remote_node_id;
} cli_options_t;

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

static void print_error(const char *operation, numalab_status_t status,
                        const numalab_error_t *error)
{
    fprintf(stderr, "%s: %s", operation, numalab_status_string(status));
    if (error != NULL && error->error_code != 0) {
        fprintf(stderr, " (code %d)", error->error_code);
    }
    fputc('\n', stderr);
}

static int print_help(FILE *stream, const char *program_name)
{
    if (fprintf(stream,
                "NUMALab v%s\n"
                "Usage: %s [benchmark|demo] [options]\n"
                "       %s topology|help|version\n\n"
                "Options (numeric values are decimal):\n"
                "  --size BYTES         Working set, 1..%u bytes (default 8388608)\n"
                "  --iterations COUNT   Workload iterations, 1..%u (default 1)\n"
                "  --warmups COUNT      Untimed warmups, 0..%u (default 1)\n"
                "  --trials COUNT       Measured trials, 1..%u (default 5)\n"
                "  --cpu ID             Allowed source CPU (default: first eligible CPU)\n"
                "  --remote-node ID     Allowed remote memory node (default: auto)\n"
                "  Transfer limit       %llu read+write bytes per run\n\n"
                "With no command, NUMALab runs the benchmark using defaults. "
                "The report states when NUMA policy or placement verification "
                "is unavailable.\n",
                NUMALAB_VERSION, program_name, program_name,
                (unsigned int)NUMALAB_MAX_BUFFER_SIZE,
                (unsigned int)NUMALAB_MAX_WORKLOAD_ITERATIONS,
                (unsigned int)NUMALAB_MAX_WARMUP_TRIALS,
                (unsigned int)NUMALAB_MAX_MEASURED_TRIALS,
                (unsigned long long)NUMALAB_MAX_TOTAL_TRANSFER_BYTES) < 0 ||
        ferror(stream) || fflush(stream) != 0 || ferror(stream)) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

static bool parse_unsigned_value(const char *text, uint64_t *value)
{
    char *end;
    unsigned long long parsed;

    if (text == NULL || text[0] < '0' || text[0] > '9') {
        return false;
    }
    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
    *value = (uint64_t)parsed;
    return true;
}

static bool parse_size_value(const char *text, size_t *value)
{
    uint64_t parsed;

    if (!parse_unsigned_value(text, &parsed) || parsed > SIZE_MAX) {
        return false;
    }
    *value = (size_t)parsed;
    return true;
}

static bool parse_cpu_value(const char *text, unsigned int *value)
{
    uint64_t parsed;

    if (!parse_unsigned_value(text, &parsed) || parsed > UINT_MAX) {
        return false;
    }
    *value = (unsigned int)parsed;
    return true;
}

static bool total_transfer_is_bounded(const cli_options_t *options)
{
    uint64_t transfer_bytes = (uint64_t)options->size;
    uint64_t run_count = (uint64_t)options->warmups +
                         (uint64_t)options->trials;
    const uint64_t factors[] = {2, options->iterations, run_count};
    size_t index;

    for (index = 0; index < sizeof(factors) / sizeof(factors[0]); ++index) {
        if (factors[index] != 0 &&
            transfer_bytes >
                NUMALAB_MAX_TOTAL_TRANSFER_BYTES / factors[index]) {
            return false;
        }
        transfer_bytes *= factors[index];
    }
    return transfer_bytes <= NUMALAB_MAX_TOTAL_TRANSFER_BYTES;
}

static void set_default_options(cli_options_t *options)
{
    *options = (cli_options_t){
        .size = 8U * 1024U * 1024U,
        .iterations = 1,
        .warmups = 1,
        .trials = 5};
}

static bool parse_options(int argc, char **argv, int first_option,
                          cli_options_t *options)
{
    int index;

    for (index = first_option; index < argc; ++index) {
        const char *option = argv[index];
        const char *value;

        if (index + 1 >= argc) {
            return false;
        }
        value = argv[++index];
        if (strcmp(option, "--size") == 0) {
            if (!parse_size_value(value, &options->size) ||
                options->size == 0 ||
                options->size > NUMALAB_MAX_BUFFER_SIZE) {
                return false;
            }
        } else if (strcmp(option, "--iterations") == 0) {
            if (!parse_size_value(value, &options->iterations) ||
                options->iterations == 0 ||
                options->iterations > NUMALAB_MAX_WORKLOAD_ITERATIONS) {
                return false;
            }
        } else if (strcmp(option, "--warmups") == 0) {
            if (!parse_size_value(value, &options->warmups) ||
                options->warmups > NUMALAB_MAX_WARMUP_TRIALS) {
                return false;
            }
        } else if (strcmp(option, "--trials") == 0) {
            if (!parse_size_value(value, &options->trials) ||
                options->trials == 0 ||
                options->trials > NUMALAB_MAX_MEASURED_TRIALS) {
                return false;
            }
        } else if (strcmp(option, "--cpu") == 0) {
            if (!parse_cpu_value(value, &options->cpu_id)) {
                return false;
            }
            options->cpu_is_set = true;
        } else if (strcmp(option, "--remote-node") == 0) {
            if (!parse_cpu_value(value, &options->remote_node_id)) {
                return false;
            }
            options->remote_node_is_set = true;
        } else {
            return false;
        }
    }
    return total_transfer_is_bounded(options);
}

static const numalab_node_t *find_node(const numalab_topology_t *topology,
                                       unsigned int node_id)
{
    size_t index;

    for (index = 0; index < topology->node_count; ++index) {
        if (topology->nodes[index].node_id == node_id) {
            return &topology->nodes[index];
        }
    }
    return NULL;
}

static const numalab_node_t *find_cpu_node(const numalab_topology_t *topology,
                                           unsigned int cpu_id)
{
    size_t node_index;

    for (node_index = 0; node_index < topology->node_count; ++node_index) {
        const numalab_node_t *node = &topology->nodes[node_index];
        size_t cpu_index;

        for (cpu_index = 0; cpu_index < node->allowed_cpu_count; ++cpu_index) {
            if (node->allowed_cpu_ids[cpu_index] == cpu_id) {
                return node;
            }
        }
    }
    return NULL;
}

static const numalab_node_t *select_source_node(
    const numalab_topology_t *topology, const cli_options_t *options,
    unsigned int *cpu_id)
{
    size_t node_index;

    if (options->cpu_is_set) {
        const numalab_node_t *node =
            find_cpu_node(topology, options->cpu_id);

        if (node != NULL) {
            *cpu_id = options->cpu_id;
        }
        return node;
    }

    for (node_index = 0; node_index < topology->node_count; ++node_index) {
        const numalab_node_t *node = &topology->nodes[node_index];

        if (node->allowed_cpu_count != 0 && node->memory_allowed &&
            node->has_memory_total && node->memory_total_bytes != 0) {
            *cpu_id = node->allowed_cpu_ids[0];
            return node;
        }
    }
    for (node_index = 0; node_index < topology->node_count; ++node_index) {
        const numalab_node_t *node = &topology->nodes[node_index];

        if (node->allowed_cpu_count != 0) {
            *cpu_id = node->allowed_cpu_ids[0];
            return node;
        }
    }
    return NULL;
}

static bool node_has_allowed_memory(const numalab_node_t *node)
{
    return node != NULL && node->memory_allowed && node->has_memory_total &&
           node->memory_total_bytes != 0;
}

static int node_memory_error(const numalab_node_t *node)
{
    return node->memory_allowed ? ENODEV : EACCES;
}

static void mark_unavailable(numalab_report_case_t *report_case,
                             numalab_status_t status, int error_code,
                             bool node_id_known, unsigned int node_id)
{
    *report_case = (numalab_report_case_t){
        .status = status,
        .error_code = error_code,
        .node_id_known = node_id_known,
        .node_id = node_id};
}

static void run_benchmark_case(
    unsigned int node_id, const cli_options_t *options,
    numalab_benchmark_result_t *result,
    numalab_report_case_t *report_case)
{
    numalab_buffer_t buffer = {0};
    numalab_placement_t placement;
    numalab_error_t error = {0};
    numalab_status_t status;
    numalab_status_t cleanup_status;
    numalab_error_t cleanup_error = {0};

    status = numalab_buffer_allocate(options->size, &buffer, &error);
    if (status == NUMALAB_STATUS_OK) {
        status = numalab_buffer_bind_node(&buffer, node_id, &error);
    }
    if (status == NUMALAB_STATUS_OK) {
        status = numalab_buffer_touch(&buffer, &error);
    }
    if (status == NUMALAB_STATUS_OK) {
        status = numalab_buffer_verify_placement(&buffer, &placement, &error);
    }
    if (status == NUMALAB_STATUS_OK) {
        status = numalab_buffer_benchmark(
            &buffer, options->warmups, options->trials, options->iterations,
            result, &error);
    }

    if (buffer.address != NULL) {
        cleanup_status = numalab_buffer_destroy(&buffer, &cleanup_error);
        if (cleanup_status != NUMALAB_STATUS_OK) {
            if (status == NUMALAB_STATUS_OK) {
                status = cleanup_status;
                error = cleanup_error;
            } else {
                print_error("Unable to release benchmark buffer",
                            cleanup_status, &cleanup_error);
            }
        }
    }

    if (status == NUMALAB_STATUS_OK) {
        *report_case = (numalab_report_case_t){
            .status = NUMALAB_STATUS_OK,
            .node_id_known = true,
            .node_id = node_id,
            .benchmark = result};
    } else {
        *result = (numalab_benchmark_result_t){0};
        mark_unavailable(report_case, status, error.error_code, true, node_id);
    }
}

static int print_topology(const numalab_topology_t *topology)
{
    size_t index;

    puts("NUMALab - NUMA topology");
    printf("Online NUMA nodes: %zu\n", topology->node_count);
    for (index = 0; index < topology->node_count; ++index) {
        const numalab_node_t *node = &topology->nodes[index];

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
           numalab_topology_supports_remote_memory(topology) ? "yes" : "no");
    if (!numalab_topology_supports_remote_memory(topology)) {
        puts("Remote benchmarking requires a distinct allowed memory node.");
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS
                                                  : EXIT_FAILURE;
}

static int run_topology(void)
{
    numalab_topology_t topology = {0};
    numalab_error_t error;
    numalab_status_t status;
    int result;

    status = numalab_topology_discover(NUMALAB_SYSFS_NODE_DIRECTORY,
                                       NUMALAB_PROC_STATUS_PATH, &topology,
                                       &error);
    if (status != NUMALAB_STATUS_OK) {
        print_error("Unable to discover NUMA topology", status, &error);
        return EXIT_FAILURE;
    }
    result = print_topology(&topology);
    numalab_topology_destroy(&topology);
    return result;
}

static int run_benchmark(const cli_options_t *options)
{
    numalab_topology_t topology = {0};
    numalab_benchmark_result_t local_result = {0};
    numalab_benchmark_result_t remote_result = {0};
    numalab_report_case_t local_case;
    numalab_report_case_t remote_case;
    numalab_affinity_t affinity = NUMALAB_AFFINITY_INITIALIZER;
    numalab_error_t error;
    numalab_error_t restore_error;
    numalab_status_t status;
    const numalab_node_t *source_node;
    const numalab_node_t *remote_node = NULL;
    unsigned int source_cpu_id = 0;
    bool affinity_bound = false;
    bool restore_failed = false;
    int result = EXIT_SUCCESS;

    status = numalab_topology_discover(NUMALAB_SYSFS_NODE_DIRECTORY,
                                       NUMALAB_PROC_STATUS_PATH, &topology,
                                       &error);
    if (status != NUMALAB_STATUS_OK) {
        print_error("Unable to discover NUMA topology", status, &error);
        return EXIT_FAILURE;
    }
    source_node = select_source_node(&topology, options, &source_cpu_id);
    if (source_node == NULL) {
        if (options->cpu_is_set) {
            fputs("Requested CPU is not online and allowed to this process.\n",
                  stderr);
        } else {
            fputs("No allowed CPU is available for the benchmark.\n", stderr);
        }
        numalab_topology_destroy(&topology);
        return EXIT_FAILURE;
    }

    if (options->remote_node_is_set) {
        remote_node = find_node(&topology, options->remote_node_id);
        if (remote_node == NULL || remote_node->node_id == source_node->node_id) {
            fputs("Requested remote node must be online and distinct from the "
                  "source node.\n",
                  stderr);
            numalab_topology_destroy(&topology);
            return EXIT_FAILURE;
        }
    } else {
        size_t index;

        for (index = 0; index < topology.node_count; ++index) {
            const numalab_node_t *candidate = &topology.nodes[index];

            if (candidate->node_id != source_node->node_id &&
                node_has_allowed_memory(candidate)) {
                remote_node = candidate;
                break;
            }
        }
    }

    local_case = (numalab_report_case_t){
        .status = NUMALAB_STATUS_NOT_SUPPORTED,
        .error_code = node_memory_error(source_node),
        .node_id_known = true,
        .node_id = source_node->node_id};
    if (node_has_allowed_memory(source_node)) {
        local_case.status = NUMALAB_STATUS_SYSTEM_ERROR;
        local_case.error_code = EIO;
    }

    if (remote_node == NULL) {
        mark_unavailable(&remote_case, NUMALAB_STATUS_NOT_SUPPORTED, ENODEV,
                         options->remote_node_is_set,
                         options->remote_node_id);
    } else if (!node_has_allowed_memory(remote_node)) {
        mark_unavailable(&remote_case, NUMALAB_STATUS_NOT_SUPPORTED,
                         node_memory_error(remote_node), true,
                         remote_node->node_id);
    } else {
        mark_unavailable(&remote_case, NUMALAB_STATUS_SYSTEM_ERROR, EIO, true,
                         remote_node->node_id);
    }

    status = numalab_affinity_bind_current_thread(source_cpu_id, &affinity,
                                                  &error);
    if (status == NUMALAB_STATUS_OK) {
        affinity_bound = true;
        if (node_has_allowed_memory(source_node)) {
            run_benchmark_case(source_node->node_id, options, &local_result,
                               &local_case);
        }
        if (node_has_allowed_memory(remote_node)) {
            run_benchmark_case(remote_node->node_id, options, &remote_result,
                               &remote_case);
        }
    } else {
        if (node_has_allowed_memory(source_node)) {
            mark_unavailable(&local_case, status, error.error_code, true,
                             source_node->node_id);
        }
        if (node_has_allowed_memory(remote_node)) {
            mark_unavailable(&remote_case, status, error.error_code, true,
                             remote_node->node_id);
        }
    }

    if (affinity_bound) {
        status = numalab_affinity_restore_current_thread(&affinity,
                                                        &restore_error);
        if (status != NUMALAB_STATUS_OK) {
            print_error("Unable to restore CPU affinity", status,
                        &restore_error);
            restore_failed = true;
        }
    }

    status = numalab_report_benchmark(stdout, source_cpu_id,
                                     source_node->node_id, &local_case,
                                     &remote_case, &error);
    if (status != NUMALAB_STATUS_OK) {
        print_error("Unable to write benchmark report", status, &error);
        result = EXIT_FAILURE;
    } else if (restore_failed) {
        result = EXIT_FAILURE;
    }

    numalab_topology_destroy(&topology);
    return result;
}

int main(int argc, char **argv)
{
    cli_options_t options;
    int first_option = 1;

    if (argc == 2 &&
        (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0)) {
        return print_help(stdout, argv[0]);
    }
    if (argc == 2 &&
        (strcmp(argv[1], "version") == 0 ||
         strcmp(argv[1], "--version") == 0)) {
        if (printf("NUMALab v%s\n", NUMALAB_VERSION) < 0 || ferror(stdout)) {
            return EXIT_FAILURE;
        }
        return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS
                                                      : EXIT_FAILURE;
    }
    if (argc >= 2 && strcmp(argv[1], "topology") == 0) {
        if (argc != 2) {
            fputs("The topology command takes no options.\n", stderr);
            return EXIT_FAILURE;
        }
        return run_topology();
    }
    if (argc >= 2 &&
        (strcmp(argv[1], "benchmark") == 0 || strcmp(argv[1], "demo") == 0)) {
        first_option = 2;
    }

    set_default_options(&options);
    if (!parse_options(argc, argv, first_option, &options)) {
        fputs("Invalid command or option value.\n", stderr);
        (void)print_help(stderr, argv[0]);
        return EXIT_FAILURE;
    }
    return run_benchmark(&options);
}
