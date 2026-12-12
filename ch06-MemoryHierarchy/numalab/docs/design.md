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

Implemented in Phase 1:

- Enumerates online NUMA nodes from the supplied sysfs node directory.
- Reads each node's online CPU list and `MemTotal`.
- Intersects node CPUs with the process's allowed CPU set and marks nodes
  inside the process's allowed memory-node set.
- Reports a remote-memory candidate only when an allowed CPU has local memory
  and a distinct allowed memory node has nonzero memory.
- Keeps requested topology paths injectable for deterministic tests.

### CPU Affinity and Memory Policy

Implemented in Phase 2:

- Pin the calling benchmark thread to one CPU while saving its prior affinity
  for explicit restoration.
- Request `MPOL_BIND` for a page-aligned mapped range and one target node.
- Surface permission, cpuset, kernel, and policy failures.
- Apply memory policy before first-touch; this operation does not move
  resident pages.

### Allocation and Placement Verification

Implemented in Phase 3:

- Allocate a page-aligned anonymous mapping up to the 256 MiB hard limit.
- Enforce policy-before-touch ordering and touch one byte on every page.
- Query actual page locations with `move_pages(2)`.
- Report requested-node and other-node page counts, and return a distinct
  placement-mismatch status if any page is not on the requested node.

### Local/Remote Workload

Implemented in Phase 4:

- Stream sequentially through every byte, reading and updating the buffer.
- Bound iteration count and return logical read/write byte counts and a
  checksum of read values.
- Reject execution unless page placement was verified and matches the
  requested node.
- Reuse this identical access pattern for local and remote placements; timing
  is left to Phase 5.

### Timing and Repeated Trials

Implemented in Phase 5:

- Perform a bounded number of untimed warmups and repeated measured trials
  using `CLOCK_MONOTONIC`.
- Preserve individual durations, compute median time, and report logical
  read-plus-write throughput per median second.
- Require a successful placement verification before running timed trials.

### Comparative Analysis

Implemented in Phase 6:

- Require verified results on the source node and a distinct remote node.
- Require identical working-set, workload, warmup, trial, and transfer settings.
- Report medians, throughputs, remote/local ratio, and percentage change.
- Describe observed performance without asserting that a particular node is
  always faster.

### Reporting

Implemented in Phase 7:

- Include source CPU/node, target memory node, working-set size, trial
  settings, placement verification, and measured results.
- Explain whether the remote case was measured or unavailable and preserve
  system failure codes.
- Include comparative ratio and relative change without asserting a fixed
  performance winner.
- Provide report formatting for the Phase 8 command-line interface.

## Planned Phases

Phase 0 - Investigation and Design

Phase 1 - NUMA Topology Discovery

Phase 2 - CPU Affinity and Memory Policy (implemented)

Phase 3 - Memory Allocation and Placement Verification (implemented)

Phase 4 - Local/Remote Memory Workload (implemented)

Phase 5 - Timing and Repeated Trials (implemented)

Phase 6 - Comparative Analysis (implemented)

Phase 7 - Reporting (implemented)

Phase 8 - NUMALab v1.0 (implemented)

## Design Boundaries

- Linux-only NUMA controls are intentional; no mandatory `libnuma` dependency.
- Memory placement must be verified, not inferred from allocation requests.
- The benchmark must not invent remote measurements on single-node systems.
- Working-set limits and failures must be explicit to avoid surprising memory
  pressure or misleading results.
- Performance results are observations and do not guarantee that local memory
  always wins for every workload or system.
