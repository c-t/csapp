# bwbench

A memory bandwidth benchmarking suite inspired by STREAM, lmbench, and modern performance-analysis tools.

## Overview

bwbench explores how memory-access patterns influence achievable memory bandwidth.

The project compares sequential, strided, random, and memcpy-based access patterns to demonstrate how locality affects throughput.

## Goals

- Measure memory bandwidth
- Compare access patterns
- Understand cache effects
- Explore locality
- Benchmark memory subsystems
- Generate optimization guidance

## Learning Objectives

- Memory bandwidth
- Cache behavior
- Spatial locality
- Stride effects
- Memory throughput
- Performance engineering

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Timing Infrastructure
- [x] Phase 2 - Sequential Benchmark
- [x] Phase 3 - Stride Benchmark
- [x] Phase 4 - Random Access Benchmark
- [ ] Phase 5 - memcpy Benchmark
- [ ] Phase 6 - Comparative Analysis
- [ ] Phase 7 - Reporting
- [ ] Phase 8 - Optimization Recommendations

## Current Features

### Timing Infrastructure

- Benchmark result abstraction
- Runtime measurement
- Bandwidth calculation
- Standardized reporting
- Reusable benchmarking framework

## Example Output

```text
bwbench - Memory Bandwidth Benchmark
Version: 0.1.0

Benchmark Result
====================================
Name            : Phase 1 Validation
Bytes Processed : 1073741824
Elapsed Time    : 0.500000 sec
Bandwidth       : 2.00 GB/s
```

### Sequential Benchmark

- Sequential read bandwidth measurement
- Sequential write bandwidth measurement
- Sequential read/write bandwidth measurement
- Streaming access analysis
- Baseline throughput measurement

## Example output

```text
Benchmark Result
====================================
Name            : Sequential Read
Bytes Processed : 536870912
Elapsed Time    : 0.189779 sec
Bandwidth       : 2.63 GB/s

Benchmark Result
====================================
Name            : Sequential Write
Bytes Processed : 536870912
Elapsed Time    : 1.804368 sec
Bandwidth       : 0.28 GB/s

Benchmark Result
====================================
Name            : Sequential Read/Write
Bytes Processed : 1073741824
Elapsed Time    : 0.286684 sec
Bandwidth       : 3.49 GB/s
```

### Stride Benchmark

- Configurable stride testing
- Cache-line utilization experiments
- Locality degradation analysis
- Bandwidth comparison across strides
- Memory access pattern evaluation

```text
Stride Benchmark
====================================================
Stride     Time(s)      GB/s
----------------------------------------------------
1          0.114088     4.38
2          0.065711     3.80
4          0.042706     2.93
8          0.031784     1.97
16         0.028945     1.08
32         0.018289     0.85
64         0.012688     0.62
```

### Random Access Benchmark

- Random index generation
- Random read benchmarking
- Locality degradation measurement
- Prefetcher effectiveness analysis
- Cache miss impact demonstration

```text
Random Access Benchmark
====================================

Benchmark Result
====================================
Name            : Random Read
Bytes Processed : 536870912
Elapsed Time    : 1.783314 sec
Bandwidth       : 0.28 GB/s
```

## Key Findings

Bandwidth varied significantly based on access pattern:

```text
| Pattern | Bandwidth |
|----------|-----------:|
| Stride 1 | 4.15 GB/s |
| Stride 64 | 0.65 GB/s |
| Random Read | 0.28 GB/s |
```

Random access achieved nearly **15× lower bandwidth** than stride-1 access.

This demonstrates the importance of locality and predictable memory access patterns.

## Current Status

Implemented:

- Timing Infrastructure
- Benchmark Reporting
- Sequential Benchmark
- Stride Benchmark

Upcoming:

- Random Access Benchmark
- memcpy Benchmark
- Comparative Analysis
- Reporting
- Optimization Recommendations

## References

- STREAM Benchmark
- lmbench
- CS:APP Chapter 6
- Intel Optimization Manual

## Build

```bash
make
```

## Run

```bash
./build/bwbench
```