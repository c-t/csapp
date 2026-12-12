# FalseShare Development Notes

## Phase 0

Project initialized.

### Objectives

- Investigate cache-line false sharing
- Distinguish false sharing from true sharing
- Define equivalent packed and padded workloads
- Identify correctness and measurement requirements
- Establish a phased implementation roadmap

### Questions

- Which cache-line size should be used by default, and how should it be exposed?
- How many worker threads and iterations should the demo use?
- Which synchronization primitive best coordinates benchmark starts?
- How many repeated trials and which summary statistic should be reported?
- How should systems with limited cores be handled?

### Design Boundaries

Phase 0 does not implement:

- Worker threads
- Counter layouts
- Timing or benchmark execution
- Hardware-counter collection

### Future Ideas

- Runtime cache-line-size selection
- CPU affinity experiments
- `perf c2c` integration
- NUMA placement comparisons
- Additional write-heavy data structures
