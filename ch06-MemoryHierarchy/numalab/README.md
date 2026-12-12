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
- [ ] Phase 1 - NUMA Topology Discovery
- [ ] Phase 2 - CPU Affinity and Memory Policy
- [ ] Phase 3 - Memory Allocation and Placement Verification
- [ ] Phase 4 - Local/Remote Memory Workload
- [ ] Phase 5 - Timing and Repeated Trials
- [ ] Phase 6 - Comparative Analysis
- [ ] Phase 7 - Reporting
- [ ] Phase 8 - NUMALab v1.0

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

## Build and Run

```bash
make
./build/numalab
```

The Phase 0 executable is only a project scaffold. NUMA operations and
measurements will be added in later phases.

## References

- CS:APP Chapter 6
- Linux `numa(7)`, `mbind(2)`, `move_pages(2)`, and `sched_setaffinity(2)`
- Linux NUMA topology in `/sys/devices/system/node`
