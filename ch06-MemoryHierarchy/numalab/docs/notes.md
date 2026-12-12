# NUMALab Development Notes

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
