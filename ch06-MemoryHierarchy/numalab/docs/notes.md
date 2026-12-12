# NUMALab Development Notes

## Phase 8

Integrated topology discovery, CPU affinity, bound buffer allocation,
placement verification, streaming workload, repeated timing, analysis, and
reporting into the v1.0 CLI. Commands include default/explicit benchmark,
topology, help, and version; benchmark parameters are range-checked before
execution. Unavailable NUMA operations are reported rather than silently
substituted.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings, runs all unit tests, checks CLI modes and rejects invalid commands
  and option ranges.
- The default benchmark reports the local `mbind` failure and unavailable
  remote case on this single-node host.

## Phase 7

Implemented report formatting for verified local/remote benchmark cases and
explicitly unavailable cases. Reports include source CPU/node, case outcomes,
verified memory nodes, working set, trial settings, medians, throughput,
transfer counts, checksum, and comparative ratio/change when valid.

Tests inspect measured and unavailable report output and verify that malformed
case/result combinations are rejected rather than rendered as successful
measurements.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings and runs all tests, including report formatting checks.
- The report function is ready for command-line integration in Phase 8.

## Phase 6

Implemented local/remote result validation and comparative analysis. The local
result must target the source node, the remote result a distinct node, and
both must have verified matching placement and identical workload settings.
The output includes median durations, throughput, remote/local throughput
ratio, and percent change relative to local throughput without assigning a
fixed performance winner.

Tests cover both ratio directions, relative change, placement and node
validation, workload compatibility, and invalid throughput metadata.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings and runs all topology, control, buffer, workload, benchmark, and
  analysis tests.
- No live remote comparison is possible on this single-node host.

## Phase 5

Implemented `CLOCK_MONOTONIC` timing around the streaming workload, bounded
untimed warmups, and repeated trials. The result retains per-trial durations,
calculates the median, and reports logical read-plus-write throughput using
that median. Placement must have been verified and matched before the runner
will start.

Tests validate parameter bounds, placement gating, positive trial durations,
median ranges for odd/even trial counts, and throughput arithmetic.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings and runs topology, control, buffer, workload, and benchmark tests.
- NUMA measurement on this host remains blocked by the earlier `mbind`
  `EINVAL`; synthetic buffer state is used to test the timing engine.

## Phase 4

Implemented a sequential read-modify-write pass over the requested buffer
bytes. Iterations are capped at 1,000; results report logical bytes read and
written and an accumulated checksum. The workload refuses to run unless
placement was queried and every page matched the requested node.

Tests check deterministic data updates, checksum and byte counts, iteration
bounds, and rejection of unverified or mismatched placement.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings and runs topology, control, buffer, and workload tests.
- Timing and local-versus-remote comparison remain for later phases.

## Phase 3

Implemented a zero-initialized buffer lifecycle: bounded anonymous mapping,
`MPOL_BIND` application before touch, one-byte-per-page first touch, and
`move_pages` placement verification. A successful query records counts on and
off the requested node; any off-node pages return a placement-mismatch status.
The maximum requested working set is 256 MiB.

Tests cover size limits, lifecycle ordering, cleanup, and policy/query outcomes.
Where the kernel denies binding or page queries, the test reports and accepts
the explicit system error rather than assuming placement.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings and runs topology, control, and buffer tests.
- This single-node host cannot demonstrate a remote-node placement mismatch.

## Phase 2

Implemented calling-thread CPU affinity with saved-mask restoration and a
Linux `mbind` wrapper that requests `MPOL_BIND` for a mapped memory range.
Memory ranges must start on a page boundary and policy should be applied
before first touch; existing resident pages are not migrated.

Control tests verify affinity pinning/restoration and memory-policy argument
validation. An actual policy request is also exercised, accepting an explicit
kernel/system error because container policy can deny `mbind`.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings and runs topology and control tests.
- Live remote memory policy remains untestable on this single-node host.

## Phase 1

Implemented Linux NUMA topology discovery. The API reads online node IDs,
per-node CPU lists and memory totals, and intersects these with the calling
process's CPU and memory-node allowances. The demo reports the discovered
nodes and whether a remote memory candidate is available.

Tests use a synthetic sysfs/proc fixture to cover non-contiguous node IDs,
CPU-mask intersection, memory-node restrictions, candidate detection, and
malformed topology data.

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds with strict C11
  warnings, runs topology tests, and prints live host topology.
- The live host exposes a single node; remote placement remains untestable here.

## Phase 0

Initialized the NUMALab project, defined its local-versus-remote placement
experiment, documented Linux-specific constraints, and created a starter
executable. No topology discovery, memory binding, placement, or benchmark
workload is implemented yet.

### Decisions

- Keep the benchmark CPU fixed while comparing local and remote memory nodes.
- Verify actual page placement before reporting a measurement.
- Treat remote testing as unavailable on a host without two accessible nodes.
- Avoid a mandatory `libnuma` dependency; use Linux system interfaces in later
  phases.
- Bound working-set sizes and report system-policy failures rather than
  silently falling back.

### Environment Observation

The current development host exposes only `node0` under
`/sys/devices/system/node`; `numactl` and `libnuma` development metadata are not
available. Multi-node behavior therefore cannot be performance-validated here.

### Future Questions

- Which Linux API combination should be used for page-placement verification
  on supported kernels?
- Should the first workload measure streaming bandwidth, pointer-chasing
  latency, or provide both?
- What safe default working-set size is appropriate for hosts with different
  memory capacities?
- How should restricted cpusets be represented in the report?

### Validation

- `make -C ch06-MemoryHierarchy/numalab clean release` builds and runs the
  Phase 0 scaffold with strict C11 warnings.
