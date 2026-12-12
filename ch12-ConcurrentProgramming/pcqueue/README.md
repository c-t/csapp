# pcqueue

pcqueue will demonstrate the bounded-buffer producer-consumer problem using
POSIX threads. Producers publish work items to a finite FIFO queue; consumers
remove and process them. The implementation is planned as a learning tool,
not a general-purpose queue library.

## Progress

- [x] Phase 0 - Investigation and design boundaries
- [ ] Phase 1 - Bounded queue core
- [ ] Phase 2 - Concurrent producer-consumer workload
- [ ] Phase 3 - Shutdown and error handling
- [ ] Phase 4 - Reporting and demonstration
- [ ] Phase 5 - Concurrency tests
- [ ] Phase 6 - pcqueue v1.0

## Phase 0 - Investigation

The central correctness requirements are bounded capacity, FIFO order, and
safe coordination when a producer reaches a full queue or a consumer reaches
an empty queue. The investigation compares synchronization choices and
defines the API, lifecycle, test strategy, and limitations before code is
introduced.

See [the investigation](docs/investigations.md), [design](docs/design.md), and
[phase notes](docs/notes.md).

## Planned scope

- A fixed-capacity circular FIFO
- Multiple producers and consumers
- Blocking push and pop operations
- Explicit shutdown and cleanup after worker threads stop
- Deterministic work-item accounting and tests for loss or duplication

The initial design is lock-based and intended to expose the synchronization
invariants. It will not be lock-free; that topic is reserved for the later
`lfqueue` project.

## Build and run

Phase 0 contains documentation only. Source, headers, a Makefile, and runnable
examples will be introduced with the implementation phases.
