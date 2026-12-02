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
- [ ] Phase 1 - Timing Infrastructure
- [ ] Phase 2 - Sequential Benchmark
- [ ] Phase 3 - Stride Benchmark
- [ ] Phase 4 - Random Access Benchmark
- [ ] Phase 5 - memcpy Benchmark
- [ ] Phase 6 - Comparative Analysis
- [ ] Phase 7 - Reporting
- [ ] Phase 8 - Optimization Recommendations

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