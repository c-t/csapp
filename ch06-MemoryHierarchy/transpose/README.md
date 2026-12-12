# transpose

transpose is an educational matrix-transpose project inspired by CS:APP
Chapter 6 and Cache Lab. It compares a straightforward transpose with a
cache-aware blocked implementation.

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Matrix generator
- [x] Phase 2 - Naive transpose
- [x] Phase 3 - Benchmark engine
- [x] Phase 4 - Blocked transpose
- [x] Phase 5 - Block-size exploration
- [x] Phase 6 - Memory-access visualization
- [x] Phase 7 - Performance reporting
- [x] Phase 8 - Optimization recommendations

## Implemented features

- Dynamic row-major matrix creation, initialization, and cleanup
- Naive and blocked transpose implementations
- Correctness checks and benchmark comparison
- Block-size exploration
- Memory-access visualizations and performance reporting

The default executable prints a small matrix example, then benchmarks
512-by-512 matrices using built-in repetition counts. It does not currently
accept command-line options for selecting dimensions or block sizes.

## Build, run, and test

From this directory:

```bash
make
./build/transpose
make test
```

The test suite checks matrix creation, rectangular transpose dimensions,
naive and blocked correctness, and multiple block sizes. Use `make clean` to
remove generated binaries and test artifacts.

## Interpreting performance

Blocking can improve locality by reusing matrix tiles, but the measured
runtime and best block size depend on the processor, cache hierarchy,
compiler and flags, workload, and system load. Earlier README measurements
reported conflicting runtimes and speedups without consistent machine
metadata, so they have been removed rather than presented as a single
reproducible result.

For future comparisons, record the CPU/cache configuration, operating system,
compiler and flags, matrix dimensions, repetition count, block sizes tested,
and complete output. Treat the program's recommendation as specific to that
run, not as a universal block-size choice.

## Project notes

- [Design](docs/design.md)
- [Investigations](docs/investigations.md)
- [Implementation notes](docs/notes.md)
