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