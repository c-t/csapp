# transpose

A cache-aware matrix transpose optimization tool inspired by CS:APP Cache Lab, HPC kernels, and modern performance-engineering techniques.

## Overview

transpose explores how memory-access patterns affect cache behavior and overall performance.

The project compares naive matrix transposition against cache-aware blocked implementations to demonstrate the impact of spatial locality, cache reuse, and memory bandwidth efficiency.

## Goals

- Understand cache-friendly programming
- Measure transpose performance
- Explore blocking and tiling techniques
- Analyze memory-access patterns
- Compare optimization strategies
- Generate performance recommendations

## Learning Objectives

- Matrix transposition
- Spatial locality
- Temporal locality
- Cache blocking
- Benchmarking
- Performance optimization

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Matrix Generator
- [x] Phase 2 - Naive Transpose
- [x] Phase 3 - Benchmark Engine
- [x] Phase 4 - Blocked Transpose
- [x] Phase 5 - Block Size Exploration
- [x] Phase 6 - Memory Access Visualization
- [x] Phase 7 - Performance Reporting
- [x] Phase 8 - Optimization Recommendations

## References

- CS:APP Chapter 6
- CS:APP Cache Lab
- BLAS
- LAPACK
- Intel Optimization Manual

## Build

```bash
make
```

## Run

```bash
./build/transpose
```

### Matrix Generator

- Dynamic matrix allocation
- Matrix initialization
- Matrix printing
- Matrix destruction
- Row-major storage layout

### Naive Transpose

- Baseline transpose implementation
- Matrix transposition validation
- Destination matrix generation
- Correctness verification
- Reference implementation for benchmarking

### Benchmark Engine

- Runtime measurement
- Throughput calculation
- Performance baseline generation
- Repeatable benchmarking
- Large matrix evaluation

### Blocked Transpose

- Cache-aware transpose implementation
- Configurable block sizes
- Tile-based processing
- Improved cache locality
- Performance comparison against naive transpose

### Block Size Exploration

- Multi-size benchmarking
- Throughput comparison
- Speedup analysis
- Optimal block-size selection
- Cache tuning experiments

### Memory Access Visualization

- Naive traversal visualization
- Blocked traversal visualization
- Tile access visualization
- Cache-locality demonstrations
- Educational access-pattern reporting

### Performance Reporting

- Consolidated performance reports
- Speedup analysis
- Best block-size reporting
- Optimization summaries
- Performance observations

## Testing

Build and run the automated unit tests:

```bash
make test
```

The test suite includes:

- `test_matrix`: verifies matrix creation, rectangular-transpose dimensions, and naive/blocked output correctness
- `test_blocked`: compares blocked transpose results against the naive implementation across multiple block sizes

Run the application build and complete test suite:

```bash
make release
```

Remove generated binaries and test artifacts:

```bash
make clean
```

## Major Findings

Benchmark Results:

- Best Block Size: 8
- Best Speedup: ~3.4x
- Throughput Improvement: >3x

Key Insight:

Cache-aware blocking can significantly improve performance without changing algorithmic complexity.

## Status

transpose v1.0 Complete

Implemented:

- Matrix Generation
- Naive Transpose
- Benchmark Engine
- Blocked Transpose
- Block Size Exploration
- Memory Access Visualization
- Performance Reporting
- Optimization Recommendations

## Key Results

Best Block Size: 8

Naive Runtime:
0.202903 sec

Best Blocked Runtime:
0.063834 sec

Best Speedup:
3.19x

Key Insight:

Cache-aware blocking delivered over 3x performance improvement without changing algorithmic complexity.