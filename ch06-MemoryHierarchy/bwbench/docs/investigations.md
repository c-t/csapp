# Phase 0 Investigation

## Problem Statement

Modern processors can execute billions of instructions per second, yet performance is frequently limited by memory bandwidth rather than computation.

Understanding memory bandwidth is essential for performance engineering.

---

# Memory Bandwidth

Bandwidth measures how much data can be transferred per unit time.

Typical units:

```text
MB/s
GB/s
```

Formula:

```text
Bandwidth =
Bytes Transferred / Time
```

---

# Access Patterns

Different access patterns produce dramatically different performance.

---

## Sequential Access

Example:

```c
for (i = 0; i < N; i++)
{
    sum += array[i];
}
```

Characteristics:

- Excellent spatial locality
- Prefetcher friendly
- High bandwidth

---

## Strided Access

Example:

```c
for (i = 0; i < N; i += stride)
{
    sum += array[i];
}
```

Characteristics:

- Partial cache-line utilization
- Reduced bandwidth
- Exposes cache effects

---

## Random Access

Example:

```c
sum += array[random_index];
```

Characteristics:

- Poor locality
- Cache unfriendly
- Low bandwidth

---

## memcpy

Example:

```c
memcpy(dst, src, bytes);
```

Characteristics:

- Highly optimized
- Architecture specific
- Often approaches peak bandwidth

---

# Existing Tools

## STREAM

Industry-standard memory bandwidth benchmark.

## lmbench

Microbenchmark suite for system-performance analysis.

## Intel VTune

Provides memory-performance insights.

---

# Project Goals

bwbench should answer:

- What is maximum achievable bandwidth?
- How does stride affect throughput?
- How expensive is random access?
- How effective is memcpy?
- Which access pattern performs best?

# Phase 1 Findings

## Benchmark Infrastructure

Before measuring memory bandwidth, a consistent timing and reporting framework is required.

The benchmark infrastructure created in this phase serves as the foundation for all future measurements.

---

## Benchmark Metrics

### Bytes Processed

Amount of memory accessed during a benchmark.

Example:

```text
1 GiB
=
1073741824 bytes
```

---

### Elapsed Time

Total benchmark runtime.

Measured in:

```text
Seconds
```

---

### Bandwidth

Measures how much data can be transferred per second.

Formula:

```text
Bandwidth =
Bytes Processed / Time
```

Units:

```text
GB/s
```

---

## Validation Example

Input:

```text
Bytes Processed : 1 GiB
Elapsed Time    : 0.5 sec
```

Output:

```text
Bandwidth : 2.00 GB/s
```

---

## Observations

All future benchmark modules will use the same measurement and reporting infrastructure.

This ensures consistent comparisons across different access patterns.

# Phase 2 Findings

## Sequential Access Benchmark

Sequential memory access represents the most cache-friendly access pattern.

Modern processors and hardware prefetchers are heavily optimized for contiguous memory traversal.

---

## Sequential Read

Example:

```c
for (i = 0; i < N; i++)
{
    sum += data[i];
}
```

Characteristics:

- Strong spatial locality
- Prefetcher friendly
- High bandwidth potential

---

## Sequential Write

Example:

```c
for (i = 0; i < N; i++)
{
    data[i] = value;
}
```

Characteristics:

- Streaming writes
- Write-combining opportunities
- Memory-subsystem dependent

---

## Sequential Read/Write

Example:

```c
dst[i] = src[i];
```

Characteristics:

- Common real-world pattern
- Represents copy-like workloads
- Useful bandwidth reference

---

## Benchmark Results

```text
Sequential Read       : 2.63 GB/s
Sequential Write      : 0.28 GB/s
Sequential Read/Write : 3.49 GB/s
```

---

## Observations

Sequential access establishes the baseline against which all future access patterns will be compared.

Later phases should demonstrate lower effective bandwidth as locality decreases.

# Phase 3 Findings

## Stride Benchmark

Stride benchmarking demonstrates how cache-line utilization influences effective memory bandwidth.

As stride size increases, fewer useful bytes are consumed from each fetched cache line.

---

## Cache-Line Utilization

Assumptions:

```text
Cache Line Size = 64 bytes
Element Size    = 8 bytes
```

Elements per cache line:

```text
64 / 8 = 8
```

---

## Stride 1

Access pattern:

```text
0 1 2 3 4 5 6 7
```

Characteristics:

- Full cache-line utilization
- Excellent locality
- Maximum bandwidth

Observed:

```text
4.38 GB/s
```

---

## Stride 8

Access pattern:

```text
0 8 16 24 ...
```

Characteristics:

- One element used per cache line
- Significant cache waste
- Reduced bandwidth

Observed:

```text
1.97 GB/s
```

---

## Stride 64

Access pattern:

```text
0 64 128 192 ...
```

Characteristics:

- Very poor cache-line utilization
- Minimal reuse
- Lowest measured bandwidth

Observed:

```text
0.62 GB/s
```

---

## Results

```text
Stride 1   : 4.38 GB/s
Stride 2   : 3.80 GB/s
Stride 4   : 2.93 GB/s
Stride 8   : 1.97 GB/s
Stride 16  : 1.08 GB/s
Stride 32  : 0.85 GB/s
Stride 64  : 0.62 GB/s
```

---

## Observations

Bandwidth decreases as stride size increases.

The benchmark clearly demonstrates the value of spatial locality and effective cache-line utilization.
