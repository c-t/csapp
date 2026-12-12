# NUMALab Design

## Objective

Demonstrate the effect of NUMA memory placement with a controlled comparison
between local and remote memory accessed from the same pinned CPU node.

## Architecture

```text
NUMA Topology Discovery
          |
          v
CPU Affinity + Memory Policy
          |
          v
Buffer Allocation and Page Touch
          |
          v
Actual Placement Verification
          |
          v
Local/Remote Access Workload
          |
          v
Timing and Repeated Trials
          |
          v
Comparative Analysis
          |
          v
Report
```

## Planned Components

### Topology Discovery

- Enumerate online NUMA nodes.
- Read each node's allowed CPUs and memory information.
- Account for online nodes and host/container constraints.
- Report remote comparison unavailable if fewer than two nodes are usable.

### CPU Affinity and Memory Policy

- Select and pin the benchmark thread to a CPU on the source node.
- Request the buffer's memory policy for a selected target node.
- Surface permission, cpuset, kernel, and policy failures.

### Allocation and Placement Verification

- Allocate a bounded page-aligned working set.
- Apply policy before first-touching pages.
- Query actual page locations and reject samples that do not match the request.

### Local/Remote Workload

- Use the same CPU, buffer size, access pattern, and iteration count for both
  placements.
- Keep the working set configurable and make cache effects visible.
- Verify workload output so the compiler cannot remove the measured accesses.

### Timing and Analysis

- Warm up and repeat measurements using a monotonic clock.
- Summarize local and remote latency or throughput without asserting a fixed
  outcome.
- Keep requested placement, verified placement, and measured performance
  distinguishable in results.

### Reporting

- Include CPU node, target memory node, working-set size, trial settings, and
  placement verification.
- Explain whether the remote case was measured or unavailable.
- Document that placement and performance depend on the host and system policy.

## Planned Phases

Phase 0 - Investigation and Design

Phase 1 - NUMA Topology Discovery

Phase 2 - CPU Affinity and Memory Policy

Phase 3 - Memory Allocation and Placement Verification

Phase 4 - Local/Remote Memory Workload

Phase 5 - Timing and Repeated Trials

Phase 6 - Comparative Analysis

Phase 7 - Reporting

Phase 8 - NUMALab v1.0

## Design Boundaries

- Linux-only NUMA controls are intentional; no mandatory `libnuma` dependency.
- Memory placement must be verified, not inferred from allocation requests.
- The benchmark must not invent remote measurements on single-node systems.
- Working-set limits and failures must be explicit to avoid surprising memory
  pressure or misleading results.
- Performance results are observations and do not guarantee that local memory
  always wins for every workload or system.
