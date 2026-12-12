# bwbench

bwbench is an educational memory-bandwidth benchmark inspired by STREAM and
CS:APP Chapter 6. It compares memory-access patterns to show how locality and
the implementation affect throughput.

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Timing infrastructure
- [x] Phase 2 - Sequential benchmarks
- [x] Phase 3 - Stride benchmarks
- [x] Phase 4 - Random-access benchmark
- [x] Phase 5 - `memcpy` benchmark
- [x] Phase 6 - Comparative analysis
- [x] Phase 7 - Reporting
- [x] Phase 8 - Optimization recommendations

## Implemented workloads

- Sequential read, write, and read/write
- Strided access
- Random reads
- `memcpy`
- Comparative reporting and optimization suggestions

The program runs its built-in workloads; it does not accept command-line
options for selecting a benchmark or configuring the workload.

## Build, run, and test

From this directory:

```bash
make
./build/bwbench
make test
```

The tests cover bandwidth calculation and benchmark result accounting,
including the sequential, stride, random, and copy workloads. Remove generated
files with `make clean`.

## Interpreting results

Throughput depends on the CPU, memory hierarchy, compiler and flags, operating
system, system load, and benchmark workload. The numerical examples recorded
during development came from different runs and lack consistent machine and
configuration metadata; they are historical observations, not expected output
or comparable performance claims.

For a reproducible comparison, record the CPU and memory configuration,
operating system, compiler and flags, workload size, and system load alongside
the complete output. A result from one machine should not be treated as a
portable bandwidth limit.

## Project notes

- [Design](docs/design.md)
- [Investigations](docs/investigations.md)
- [Implementation notes](docs/notes.md)
