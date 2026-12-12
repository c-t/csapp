# NUMALab

NUMALab is an educational Linux tool for exploring how NUMA memory placement
affects access performance. The planned experiment compares memory placed on
the benchmark CPU's local NUMA node with memory placed on a different node.

## Goals

- Discover available NUMA nodes and their CPU/memory topology
- Pin benchmark execution to a known CPU node
- Request and verify memory placement
- Compare local and remote sequential-memory throughput
- Explain placement, affinity, and measurement limitations

## Progress

- [x] Phase 0 - Investigation and Design
- [x] Phase 1 - NUMA Topology Discovery
- [x] Phase 2 - CPU Affinity and Memory Policy
- [x] Phase 3 - Memory Allocation and Placement Verification
- [x] Phase 4 - Local/Remote Memory Workload
- [x] Phase 5 - Timing and Repeated Trials
- [x] Phase 6 - Comparative Analysis
- [x] Phase 7 - Reporting
- [x] Phase 8 - NUMALab v1.0

## Experiment Model

```text
Pinned benchmark CPU on node A
       |
       +--> Buffer allocated on node A (local case)
       |
       +--> Buffer allocated on node B (remote case)
                       |
                       v
             Verify actual page placement
                       |
                       v
              Run identical access workload
```

The local and remote cases must use the same CPU, working-set size, access
pattern, and iteration count. The tool will report the requested and verified
memory nodes instead of assuming that a memory policy succeeded.

NUMA support depends on the host and its allowed CPU/memory sets. A remote
comparison requires at least two accessible NUMA nodes; on a single-node host,
NUMALab must report that the comparison is unavailable rather than simulate a
remote result.

## Phase 0: Investigation and Design

Phase 0 defines the experiment and implementation roadmap. It does not yet
discover topology, bind CPUs or memory, allocate benchmark buffers, or measure
performance.

## Phase 1: NUMA Topology Discovery

Phase 1 reads online nodes and per-node CPU lists and memory totals from a
caller-selected sysfs node directory. It intersects node CPU lists and node
IDs with the current process's `Cpus_allowed_list` and `Mems_allowed_list` from
`/proc/self/status`. The output distinguishes physical topology from resources
available to this process. A topology query identifies possible remote targets
but does not guarantee that later memory-policy requests will succeed.

The discovery API accepts sysfs and proc paths so tests can use synthetic
topology fixtures. The demo reads the host defaults and reports whether a
remote memory candidate is visible. This host currently exposes only one NUMA
node, so no remote benchmark is available here.

## Phase 2: CPU Affinity and Memory Policy

The Linux control API can pin the calling thread to an allowed CPU while
retaining its original affinity for explicit restoration. It can also request
`MPOL_BIND` for a page-aligned mapped memory range and a selected NUMA node.
Apply the memory policy before touching pages; the request does not migrate
pages already resident in the range. Kernel, permission, and cpuset failures
are returned to the caller rather than silently ignored.

The policy API is ready for the allocation and page-placement work in Phase 3.
This host has one accessible memory node, so it cannot validate remote binding.

## Phase 3: Memory Allocation and Placement Verification

Phase 3 adds bounded anonymous mappings (maximum 256 MiB), explicit memory
policy application, page-by-page first touch, and actual page-location queries
through Linux `move_pages(2)`. The API enforces the order: allocate, bind,
touch, then verify. It reports page counts and returns a placement-mismatch
status unless every page is on the requested node. Kernel restrictions on
page-location queries are reported as errors; requested placement is never
treated as proof of actual placement.

The current host has one accessible NUMA node. Local placement can be queried
when the kernel permits it, but a remote placement mismatch cannot be
demonstrated on this host.

## Phase 4: Local/Remote Memory Workload

The streaming workload reads and updates every byte of the requested buffer in
order for up to 1,000 iterations. It returns read/write byte counts and a
checksum of the values read. It refuses to run until placement has been
verified and all pages match the requested node. This provides identical work
for future local and remote comparisons; timing and comparative analysis are
left to later phases.

## Phase 5: Timing and Repeated Trials

The benchmark runner performs up to 10 untimed warmups and records 1–100
measured trials with `CLOCK_MONOTONIC`. It reports each trial duration, the
median duration, and logical throughput (bytes read plus bytes written per
median second), along with per-trial byte counts and checksum. It requires a
successful placement verification and uses the same workload iteration count
for every trial. Local/remote comparisons and result interpretation are left
to later phases.

## Phase 6: Comparative Analysis

The analysis API accepts a verified local result on the source CPU's NUMA node
and a verified remote result on a distinct node. It rejects mismatched working
sets, iteration counts, warmups, trial counts, or byte counts. For valid
results it reports local and remote medians and throughput, the remote/local
throughput ratio, and the percentage change relative to local throughput. It
reports observations only; remote memory is not assumed to be slower or local
memory faster. If either measurement is unavailable or invalid, no comparison
is produced.

## Phase 7: Reporting

The report API formats source CPU/node, local and remote case status, verified
memory node, placement, working-set size, trial settings, median, throughput,
transfer counts, and checksum. It includes the comparative ratio and relative
change when both measurements are valid. Failed or unavailable cases include
their status and system error code, and the report explicitly says when a
comparison could not be made. The API is ready for command-line integration
in Phase 8.

## Build and Run

```bash
make
./build/numalab
./build/numalab demo
./build/numalab help
./build/numalab topology
./build/numalab version
./build/numalab benchmark --size 8388608 --iterations 1 --warmups 1 --trials 5
make test
make release
```

With no command, NUMALab runs the default benchmark. Options include buffer
size in bytes, workload iterations, warmups, measured trials, source CPU, and
remote memory node. The CLI bounds the combined read/write transfer to 8 GiB
per run. `version` prints the v1.0 release; `topology` prints discovered
resources. Benchmark and report output explicitly mark unsupported or
unavailable cases. This host has one NUMA node and rejects `mbind`, so it
cannot produce a local/remote performance comparison.

## References

- CS:APP Chapter 6
- Linux `numa(7)`, `mbind(2)`, `move_pages(2)`, and `sched_setaffinity(2)`
- Linux NUMA topology in `/sys/devices/system/node`
