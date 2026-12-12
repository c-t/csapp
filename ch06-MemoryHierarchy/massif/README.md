# Massif

Massif is an educational heap-usage profiler for Chapter 6 of CS:APP. It
focuses on how live heap usage changes over time, where peak usage occurs, and
which logical allocation contexts account for that usage.

## Goals

- Track current and peak requested heap bytes
- Capture heap-usage snapshots over a profiling run
- Attribute live bytes to named allocation contexts
- Render a readable usage timeline and peak summary
- Keep measurements deterministic and understandable

## Learning Objectives

- Heap usage versus allocation counts
- Current and peak memory accounting
- Snapshot-based profiling
- Allocation-context attribution
- Limits of requested-byte accounting

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Allocation Event Tracking
- [x] Phase 2 - Snapshots and Peak Usage
- [x] Phase 3 - Context Attribution
- [x] Phase 4 - Timeline and Report
- [x] Phase 5 - Workloads and CLI
- [x] Phase 6 - Massif v1.0

## Scope

This project is a small, standalone C profiler inspired by Massif. It uses
explicit allocation and release events, does not intercept arbitrary process
allocations, and does not require Valgrind. It reports requested bytes tracked
by its API; it does not claim to measure allocator metadata, process RSS, or
stack usage.

Unlike MemProf, which retains allocation history and reports potential
unreleased allocations, Massif will emphasize heap-usage snapshots, peak
usage, and the contexts contributing to the profile.

## Planned Profile

```text
Allocation/release events
          |
          v
   Current heap bytes
          |
          +--> Peak usage
          |
          +--> Timed or explicit snapshots
                    |
                    +--> Context attribution
                    |
                    +--> Usage timeline and report
```

## Phase 0 - Investigation

Massif-style profiling answers how much heap is in use at points during a run,
how usage changes over time, and where the peak occurs. A sequence of snapshots
is therefore more informative for this tool than a list of allocation events
alone.

The educational implementation will accept explicit allocation and release
events from its caller. This avoids allocator interposition and makes
workloads reproducible, but means uninstrumented allocations are not included.
Snapshots and context summaries will be derived only from events received by
the profiler.

See [the investigation notes](docs/investigations.md) for the measurement
model, design boundaries, and phase findings.

## Phase 1 - Allocation Event Tracking

`massif_tracker_t` tracks currently active allocation addresses and their
requested byte sizes. Call `massif_track_allocation` after an allocation
succeeds, and call `massif_track_release` before freeing it. The tracker
rejects null and duplicate addresses, unknown releases, and byte-count
overflow without partially updating its state.

The tracker exposes current allocation count, current bytes, and peak bytes.
Released addresses are removed from the active table, so an address may be
tracked again after release. Zero-byte events count as active allocations but
do not increase byte totals. Phase 3 extends allocation events with context
labels.

Build and run the Phase 1 checks:

```bash
make
make test
```

## Phase 2 - Snapshots and Peak Usage

`massif_take_snapshot` captures the current allocation count and requested
bytes, the lifetime peak, and the peak observed since the previous snapshot.
Snapshots receive increasing sequence numbers, are retained by the tracker,
and can be retrieved by index. Capturing a snapshot starts the next interval
with the current heap size as its baseline. Snapshot history grows
dynamically and is released when the tracker is destroyed.

The tests cover empty and populated snapshots, interval peak reset, persistent
lifetime peaks, snapshot history growth, and invalid snapshot queries.

## Phase 3 - Context Attribution

Allocation events now include a caller-provided context label. Labels are
copied by the tracker, and allocations with the same case-sensitive label are
aggregated. Each snapshot stores only contexts with active allocations, in
first-seen order, with their active counts and requested bytes.
`massif_get_snapshot_context` returns an indexed context summary; its label
remains valid until the tracker is destroyed. Historical context summaries
remain unchanged when later events alter live usage.

## Phase 4 - Timeline and Report

`massif_write_report` writes the current heap total, lifetime peak, snapshot
timeline, and per-snapshot context summaries to a caller-provided stream. The
ASCII bars scale current snapshot usage against lifetime peak bytes. Context
labels are escaped so control characters cannot disrupt the report layout.
Runs without snapshots are reported explicitly, and invalid tracker state or
stream failures return an error status.

## Phase 5 - Workloads and CLI

The deterministic demo allocates and releases real heap blocks, recording six
snapshots across the `input`, `cache`, and `scratch` contexts. Its peak
requested heap usage is 5120 bytes; the final heap is empty. Run it with
`./build/massif` or `./build/massif demo`; `help` prints usage and `version`
prints `Massif v1.0`. The demo requires an initialized tracker with no active
allocations or prior snapshots.

## Phase 6 - Massif v1.0

Phase 6 integrates the profiler, deterministic demo, documentation, tests, and
release checks. The version is defined in the public header and shown by the
CLI. The `release` target builds the library and executable, runs the unit and
CLI checks, and executes the help, version, and demo modes.

## Build and Run

```bash
make
./build/massif
./build/massif demo
./build/massif help
./build/massif version
make test
make release
```

## References

- CS:APP Chapter 6
- Valgrind Massif heap profiling concepts
- C allocation and ownership models
