# NUMALab Phase 0 Investigation

## Phase 1: Topology Discovery Findings

- Linux sysfs exposes online NUMA nodes and per-node CPU lists and memory
  totals under `/sys/devices/system/node`.
- `/proc/self/status` provides effective `Cpus_allowed_list` and
  `Mems_allowed_list` masks, which can further restrict resources visible to a
  process or container.
- Topology and allowed masks identify candidate source/target nodes only.
  Memory policy and actual page placement still require separate requests and
  verification in later phases.
- The discovery API accepts sysfs and proc paths for fixture-based tests; the
  demo uses the host paths.
- The current development host exposes only `node0`, so only single-node
  discovery can be validated against live sysfs here.

## Problem Statement

On a NUMA system, memory is divided into nodes attached to different processors
or processor groups. A CPU can access memory on other nodes, but remote access
may have different latency and bandwidth from access to local memory.

NUMALab will isolate this effect by holding the executing CPU and access
pattern constant while changing the requested memory node.

## NUMA Placement Concepts

- **CPU affinity** constrains which CPUs may execute a benchmark thread.
- **Memory policy** requests where newly faulted pages should be allocated.
- **First touch** is the common default policy: the CPU that first writes a
  page often determines its placement.
- **Actual placement** can differ from the request because of cpusets,
  permissions, memory pressure, policy limits, or kernel behavior.

CPU affinity and memory placement are separate controls. A valid comparison
must record both, touch the pages only after applying the intended policy, and
verify page locations before accepting timing data.

Phase 2 implements thread affinity through `sched_getaffinity` and
`sched_setaffinity`, saving the original mask for restoration. Memory placement
requests use `mbind` with `MPOL_BIND` on a page-aligned range. The call is made
before first-touch and does not migrate pages already resident in that range.
Permission and kernel failures remain visible to callers.

Phase 3 adds bounded anonymous mappings, enforces policy-before-touch order,
and queries resident page locations through `move_pages`. A placement request
is accepted only when every queried page is on the requested node; permission
or kernel restrictions prevent verification rather than producing a
success-shaped result.

Phase 4 uses a sequential read-modify-write pass over the buffer and records
the logical transfer counts and checksum. The workload is shared by future
local and remote trials and is gated on successful placement verification.

Phase 5 times that workload with `CLOCK_MONOTONIC`, performs bounded warmups
and repeated trials, and reports raw durations, median time, and logical
read-plus-write throughput. Local/remote comparison remains a later phase.

Phase 6 compares only verified results with matching workload and trial
settings. It reports a remote/local throughput ratio and relative change but
does not encode an assumption about which node should be faster.

Phase 7 formats those results alongside source CPU/node, target memory node,
placement verification, trial settings, and explicit unavailable/error
statuses. It also reports when a comparison could not be made.

Phase 8 wires the experiment into the `benchmark`, `topology`, `help`, and
`version` commands, while keeping parameter bounds and NUMA system failures
visible in the report.

## Planned Experiment

For a selected CPU on node A:

1. Allocate and bind a buffer to node A, touch it, verify placement, and measure
   the workload (local case).
2. Allocate and bind an equivalent buffer to a different accessible node B,
   touch it, verify placement, and run the same workload from the same CPU
   (remote case).
3. Repeat each case and compare medians.

The working set should be configurable and large enough to reduce the chance
that the complete test remains in cache. It must remain bounded to avoid
uncontrolled memory pressure. The initial workload will use a sequential
read/write or streaming access pattern; both cases must use identical work.

## Linux Interface and Dependencies

The project is scoped to Linux because topology, affinity, and NUMA memory
policies use Linux interfaces. The initial design avoids a mandatory `libnuma`
dependency: topology can be discovered from sysfs, affinity through POSIX/Linux
thread controls, and memory policy/placement through Linux interfaces such as
`mbind` and `move_pages`.

These controls can be restricted by containers, cpusets, permissions, and
kernel configuration. Each operation must report failure explicitly. The tool
must not silently fall back to ordinary allocation and then label the result
"remote".

## Host Observation

At Phase 0 on the current development host, `/sys/devices/system/node` exposes
only `node0`; `numactl`, the `libnuma` header, and its pkg-config metadata are
unavailable. This is an environment observation, not a project requirement.
The host cannot validate a local-versus-remote performance comparison, so
remote-case testing must be performed on a multi-node system or mocked at the
topology-discovery layer.

## Measurement Caveats

- A remote node is not necessarily the same distance from every CPU.
- CPU migration invalidates the intended locality comparison; pinning is
  required and its success must be checked.
- Requested memory policy is not proof of actual page placement.
- Page faults, cache state, automatic NUMA balancing, transparent huge pages,
  and memory pressure can affect results.
- Results are system-specific observations, not guaranteed performance wins.

## Phase 0 Findings

- NUMALab focuses on placement locality, not general memory bandwidth patterns.
- The controlled comparison keeps the benchmark CPU fixed and changes only the
  memory node.
- Page placement verification is required before a sample is accepted.
- A remote experiment is unavailable when fewer than two nodes are accessible;
  no synthetic remote result should be produced.
- Linux-specific controls are justified, but `libnuma` will not be mandatory.

## References

- Linux manual pages: `numa(7)`, `mbind(2)`, `move_pages(2)`,
  `sched_setaffinity(2)`
- Linux NUMA sysfs documentation: `/sys/devices/system/node`
- CS:APP Chapter 6 memory hierarchy material
