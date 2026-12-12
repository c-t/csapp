# cachevec

cachevec is an educational toolkit for exploring how memory layout and access
patterns affect vector-processing performance.

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Vector infrastructure
- [x] Phase 2 - Basic vector operations
- [x] Phase 3 - Benchmark engine
- [x] Phase 4 - Stride experiments
- [x] Phase 5 - Loop unrolling
- [x] Phase 6 - Comparative analysis
- [x] Phase 7 - Reporting
- [x] Phase 8 - Optimization recommendations

## Implemented workloads

- Dynamic vector allocation and cleanup
- Addition, scaling, and dot product
- Stride and loop-unrolling experiments
- Comparative analysis, reporting, and optimization suggestions

The default executable prints a small correctness example, then benchmarks
vector workloads using built-in sizes and repetition counts. It does not
currently accept command-line options to configure those workloads.

## Build, run, and test

From this directory:

```bash
make
./build/cachevec
make test
```

The automated tests cover vector allocation and operations, bandwidth
calculation, stride experiments, and unrolling benchmarks. `make clean`
removes generated binaries and test artifacts.

## Interpreting results

Measured throughput varies with the processor, memory hierarchy, compiler and
flags, operating system, and system load. The numerical results recorded
during development do not include consistent machine and configuration
metadata, and several were measured in different runs. They are illustrative
observations, not expected output or comparable performance claims.

When recording a new result, capture the CPU and memory configuration,
operating system, compiler and flags, workload size, repetition count, and
complete output. In particular, do not infer a general speedup from one
uncontrolled run.

## Project notes

- [Design](docs/design.md)
- [Investigations](docs/investigations.md)
- [Implementation notes](docs/notes.md)
