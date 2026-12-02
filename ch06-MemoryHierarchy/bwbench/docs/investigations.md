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