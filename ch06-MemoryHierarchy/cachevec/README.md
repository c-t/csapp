# cachevec

A cache-aware vector processing and optimization toolkit inspired by CS:APP, STREAM, BLAS, and modern performance-engineering techniques.

## Overview

cachevec explores how memory layout, cache locality, access patterns, and loop optimizations affect vector-processing performance.

The project compares multiple vector kernels and optimization strategies to demonstrate the relationship between cache behavior and throughput.

## Goals

- Understand cache-aware vector processing
- Measure vector-operation performance
- Explore memory locality
- Evaluate stride effects
- Investigate loop optimizations
- Generate performance recommendations

## Learning Objectives

- Vector operations
- Cache locality
- Memory bandwidth
- Loop optimization
- Throughput analysis
- Performance engineering

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Vector Infrastructure
- [x] Phase 2 - Basic Vector Operations
- [x] Phase 3 - Benchmark Engine
- [x] Phase 4 - Stride Experiments
- [x] Phase 5 - Loop Unrolling
- [x] Phase 6 - Comparative Analysis
- [x] Phase 7 - Reporting
- [x] Phase 8 - Optimization Recommendations	

### Vector Infrastructure

- Dynamic vector allocation
- Dynamic vector cleanup
- Sequential initialization
- Contiguous memory layout
- Vector validation framework

```text
cachevec - Cache Aware Vector Toolkit
Version: 0.1.0

Vector (8)
====================
1.00 2.00 3.00 4.00 5.00 6.00 7.00 8.00
```

### Basic Vector Operations

- Vector addition
- Vector scaling
- Dot product computation
- Correctness validation
- Benchmark-ready computational kernels

```text
Vector A
Vector (4)
====================
1.00 2.00 3.00 4.00

Vector B
Vector (4)
====================
1.00 2.00 3.00 4.00

A + B
Vector (4)
====================
2.00 4.00 6.00 8.00

Scale A by 2
Vector (4)
====================
2.00 4.00 6.00 8.00

Dot Product : 60.00
```

### Benchmark Engine

- Runtime measurement
- Throughput calculation
- Bandwidth estimation
- Kernel benchmarking
- Performance reporting

### Stride Experiments

- Configurable stride testing
- Locality impact analysis
- Throughput comparison
- Bandwidth comparison
- Cache-line utilization experiments

### Key Finding

Measured bandwidth decreased from:

```text
7.73 GB/s
```

to:

```text
0.90 GB/s
```

as stride increased from:

```text
1 → 64
```

This demonstrates the impact of cache locality on vector-processing performance.

### Loop Unrolling

- Unroll ×2 implementation
- Unroll ×4 implementation
- Unroll ×8 implementation
- Throughput comparison
- Instruction-level optimization analysis

## Loop Unrolling Results

```text
| Kernel 				| Ops/sec 		| GB/s 	|
|----------				|----------:	|------:|
| Baseline Vector Add 	| 395,926,613 	| 8.85 	|
| Unroll ×2 			| 431,686,853 	| 9.65 	|
| Unroll ×4 			| 452,278,482 	| 10.11 |
| Unroll ×8 			| 479,851,364 	| 10.73 |
```

### Best Result

```text
Unroll ×8
```

### Improvement

```text
10.73 / 8.85
≈ 1.21x
```

Approximately:

```text
21%
```

higher bandwidth than the baseline implementation.

## Comparative Analysis

```text
| Optimization 			| Bandwidth 	|
|-----------------------|--------------:|
| Vector Add Baseline 	| 8.85 GB/s 	|
| Stride Best 			| 7.98 GB/s 	|
| Stride Worst 			| 0.90 GB/s 	|
| Unroll ×2 			| 9.65 GB/s 	|
| Unroll ×4 			| 10.11 GB/s 	|
| Unroll ×8 			| 10.73 GB/s 	|
```

### Optimization Impact

Locality Impact:

```text
7.98 / 0.90
≈ 8.87x
```

Loop-Unrolling Impact:

```text
10.73 / 8.85
≈ 1.21x
```

### Key Finding

Memory locality produced a much larger optimization benefit than loop unrolling.

## Current Status

Implemented:

- Vector Infrastructure
- Basic Vector Operations
- Benchmark Engine
- Stride Experiments
- Loop Unrolling
- Comparative Analysis
- Reporting
- Optimization Recommendations

## Reporting

The reporting feature generates detailed output on vector operations, benchmarking results, stride experiment outcomes, and loop unrolling effects.

### Sample Report

```text
Cachevec Report
====================

Vector Operations:
- Addition, Scaling, Dot Product

Benchmark Results:
- Ops/sec, GB/s

Stride Experiment Results:
- Stride Size, Bandwidth, Cache Utilization

Loop Unrolling Effects:
- Unroll Factor, Ops/sec, GB/s

Optimization Recommendations:
- Based on comparative analysis
```

## References

- CS:APP Chapter 6
- STREAM Benchmark
- BLAS
- Intel Optimization Manual
- Agner Fog Optimization Manuals

## Build

```bash
make
```

## Run

```bash
./build/cachevec
```

## Test

```bash
make test
```

The test suite validates vector allocation and operations, bandwidth calculation, stride experiments, and unrolling benchmarks.

## Release

```bash
make release
```

The release target builds the application, runs all tests, and performs a release run.