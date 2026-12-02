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
- [x] Phase 5 - memcpy Benchmark
- [x] Phase 6 - Comparative Analysis
- [x] Phase 7 - Reporting
- [x] Phase 8 - Optimization Recommendations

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

### memcpy Benchmark

- Optimized memory-copy measurement
- Library routine evaluation
- Memory transfer throughput analysis
- Comparison against manual access patterns
- Peak bandwidth estimation

```text
memcpy Benchmark
====================================

Benchmark Result
====================================
Name            : memcpy
Bytes Processed : 1073741824
Elapsed Time    : 0.034586 sec
Bandwidth       : 28.91 GB/s
```

## Key Findings

Measured bandwidth:

```text
| Benchmark | Bandwidth |
|-----------|----------:|
| Sequential Read | 2.60 GB/s |
| Sequential Write | 1.17 GB/s |
| Sequential Read/Write | 2.94 GB/s |
| Random Read | 0.30 GB/s |
| memcpy | 28.91 GB/s |
```

The optimized `memcpy()` implementation achieved nearly **10× higher bandwidth** than the manual sequential read/write benchmark.

### Comparative Analysis

- Consolidated benchmark summary
- Best and worst bandwidth identification
- Locality impact analysis
- Cross-benchmark comparisons
- Performance ranking

```text
Comparative Analysis
====================================================
Benchmark                GB/s
----------------------------------------------------
Sequential Read          2.52
Sequential Write         1.29
Sequential Read/Write    3.25
Stride Best             4.12
Stride Worst            0.79
Random Read             0.33
memcpy                 28.49

Key Findings
----------------------------------------------------
Best Bandwidth : 28.49 GB/s
Worst Bandwidth: 0.33 GB/s
Locality Impact: 12.62x
```

## Key Findings

Measured bandwidth ranged from:

```text
0.33 GB/s
```

to:

```text
28.49 GB/s
```

depending on access pattern and implementation.

### Best Performance

```text
memcpy
28.49 GB/s
```

### Worst Performance

```text
Random Read
0.33 GB/s
```

### Locality Impact

```text
Stride Best : 4.12 GB/s
Random Read : 0.33 GB/s
```

Result:

```text
12.62x performance difference
```

due solely to memory-access locality.

## Implemented Features

### Benchmark Infrastructure

- Timing framework
- Bandwidth calculations
- Result reporting

### Memory Access Benchmarks

- Sequential Read
- Sequential Write
- Sequential Read/Write
- Stride Access
- Random Access
- memcpy

### Analysis

- Comparative analysis
- Performance reporting
- Optimization recommendations

## Major Findings

### Best Bandwidth

```text
29.96 GB/s
```

Observed using:

```text
memcpy
```

### Worst Bandwidth

```text
0.33 GB/s
```

Observed using:

```text
Random Read
```

### Locality Impact

```text
13.21x
```

difference between best stride access and random access.

### Overall Performance Spread

```text
90.72x
```

difference between highest and lowest measured throughput.

### Key Insight

Memory-access patterns and implementation quality have a profound impact on achievable memory bandwidth.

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

## Testing

Build and run the automated unit tests:

```bash
make test
```

The test suite includes:

- `test_report`: validates bandwidth calculation and zero/negative-duration handling
- `test_benchmarks`: validates benchmark names and byte-processing accounting for sequential, stride, random, and memcpy workloads

Run the application build and test suite together:

```bash
make release
```

Remove generated binaries:

```bash
make clean
```