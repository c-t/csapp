#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../include/numalab.h"

static void make_path(char *path, size_t capacity, const char *directory,
                      const char *name)
{
    int length = snprintf(path, capacity, "%s/%s", directory, name);

    assert(length >= 0);
    assert((size_t)length < capacity);
}

static void write_file(const char *path, const char *contents)
{
    FILE *stream = fopen(path, "w");

    assert(stream != NULL);
    assert(fputs(contents, stream) >= 0);
    assert(fclose(stream) == 0);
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

static void test_topology_fixture(void)
{
    char temporary_root[] = "/tmp/numalab-topology-XXXXXX";
    char sysfs_directory[PATH_MAX];
    char node0_directory[PATH_MAX];
    char node2_directory[PATH_MAX];
    char online_path[PATH_MAX];
    char cpulist_path[PATH_MAX];
    char meminfo_path[PATH_MAX];
    char proc_status_path[PATH_MAX];
    numalab_topology_t topology = {0};
    numalab_error_t error;
    numalab_status_t status;
    const numalab_node_t *node0;
    const numalab_node_t *node2;

    assert(mkdtemp(temporary_root) != NULL);
    make_path(sysfs_directory, sizeof(sysfs_directory), temporary_root, "node");
    assert(mkdir(sysfs_directory, 0700) == 0);
    make_path(node0_directory, sizeof(node0_directory), sysfs_directory,
              "node0");
    make_path(node2_directory, sizeof(node2_directory), sysfs_directory,
              "node2");
    assert(mkdir(node0_directory, 0700) == 0);
    assert(mkdir(node2_directory, 0700) == 0);
    make_path(online_path, sizeof(online_path), sysfs_directory, "online");
    make_path(proc_status_path, sizeof(proc_status_path), temporary_root,
              "status");
    write_file(online_path, "0,2\n");

    make_path(cpulist_path, sizeof(cpulist_path), node0_directory, "cpulist");
    write_file(cpulist_path, "0-3,8\n");
    make_path(meminfo_path, sizeof(meminfo_path), node0_directory, "meminfo");
    write_file(meminfo_path, "Node 0 MemTotal: 4096 kB\n");
    make_path(cpulist_path, sizeof(cpulist_path), node2_directory, "cpulist");
    write_file(cpulist_path, "4-7,9\n");
    make_path(meminfo_path, sizeof(meminfo_path), node2_directory, "meminfo");
    write_file(meminfo_path, "Node 2 MemTotal: 8192 kB\n");
    write_file(proc_status_path,
               "Name:\tnumalab-test\n"
               "Cpus_allowed_list:\t1,7,9\n"
               "Mems_allowed_list:\t0-2\n");

    status = numalab_topology_discover(sysfs_directory, proc_status_path,
                                       &topology, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(topology.node_count == 2);
    node0 = find_node(&topology, 0);
    node2 = find_node(&topology, 2);
    assert(node0 != NULL);
    assert(node2 != NULL);
    assert(node0->cpu_count == 5);
    assert(node0->allowed_cpu_count == 1);
    assert(node0->allowed_cpu_ids[0] == 1);
    assert(node0->memory_total_bytes == UINT64_C(4194304));
    assert(node0->memory_allowed);
    assert(node2->cpu_count == 5);
    assert(node2->allowed_cpu_count == 2);
    assert(node2->allowed_cpu_ids[0] == 7);
    assert(node2->allowed_cpu_ids[1] == 9);
    assert(node2->memory_total_bytes == UINT64_C(8388608));
    assert(node2->memory_allowed);
    assert(numalab_topology_supports_remote_memory(&topology));
    numalab_topology_destroy(&topology);

    write_file(proc_status_path,
               "Cpus_allowed_list:\t1\n"
               "Mems_allowed_list:\t0\n");
    status = numalab_topology_discover(sysfs_directory, proc_status_path,
                                       &topology, &error);
    assert(status == NUMALAB_STATUS_OK);
    node2 = find_node(&topology, 2);
    assert(node2 != NULL);
    assert(node2->allowed_cpu_count == 0);
    assert(!node2->memory_allowed);
    assert(!numalab_topology_supports_remote_memory(&topology));
    numalab_topology_destroy(&topology);

    write_file(cpulist_path, "4-x\n");
    status = numalab_topology_discover(sysfs_directory, proc_status_path,
                                       &topology, &error);
    assert(status == NUMALAB_STATUS_PARSE_ERROR);
    assert(error.error_code == EINVAL);
    assert(topology.nodes == NULL);
    assert(topology.node_count == 0);

    assert(unlink(proc_status_path) == 0);
    assert(unlink(online_path) == 0);
    make_path(cpulist_path, sizeof(cpulist_path), node0_directory, "cpulist");
    assert(unlink(cpulist_path) == 0);
    make_path(meminfo_path, sizeof(meminfo_path), node0_directory, "meminfo");
    assert(unlink(meminfo_path) == 0);
    assert(rmdir(node0_directory) == 0);
    make_path(cpulist_path, sizeof(cpulist_path), node2_directory, "cpulist");
    assert(unlink(cpulist_path) == 0);
    make_path(meminfo_path, sizeof(meminfo_path), node2_directory, "meminfo");
    assert(unlink(meminfo_path) == 0);
    assert(rmdir(node2_directory) == 0);
    assert(rmdir(sysfs_directory) == 0);
    assert(rmdir(temporary_root) == 0);
}

int main(void)
{
    test_topology_fixture();
    puts("test_topology: PASS");
    return EXIT_SUCCESS;
}
