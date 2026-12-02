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

# Phase 4 Findings

## Random Access Benchmark

Random memory access removes most opportunities for cache reuse and hardware prefetching.

This benchmark demonstrates the cost of poor locality.

---

## Access Pattern

Sequential:

```text
0 1 2 3 4 5 6 ...
```

Characteristics:

- Predictable
- Prefetch friendly
- Cache friendly

---

Random:

```text
42 188734 17 91233 5 ...
```

Characteristics:

- Unpredictable
- Prefetch resistant
- Cache unfriendly

---

## Benchmark Result

```text
Random Read : 0.28 GB/s
```

Compared with:

```text
Stride 1 : 4.15 GB/s
```

---

## Relative Performance

```text
4.15 / 0.28
≈ 14.8
```

Random access delivered approximately:

```text
15x less bandwidth
```

than stride-1 access.

---

## Observations

The benchmark clearly demonstrates the value of:

- Spatial locality
- Cache reuse
- Hardware prefetching

When these mechanisms become ineffective, effective memory bandwidth drops dramatically.

---

## Educational Outcome

Performance depends not only on hardware but also on how memory is accessed.

Access patterns can easily dominate overall throughput.

# Phase 5 Findings

## memcpy Benchmark

The memcpy benchmark evaluates highly optimized memory-copy routines provided by the system C library.

Modern memcpy implementations use architecture-specific optimizations such as:

- SIMD instructions
- Loop unrolling
- Software prefetching
- Optimized memory-transfer paths

---

## Benchmark Result

```text
Bandwidth : 28.91 GB/s
```

This was the highest bandwidth observed during testing.

---

## Comparison

Manual read/write loop:

```text
2.94 GB/s
```

memcpy:

```text
28.91 GB/s
```

Speedup:

```text
28.91 / 2.94
≈ 9.8x
```

---

## Observations

The benchmark highlights the effectiveness of optimized library routines.

Applications should prefer tested library functions over custom copy implementations whenever possible.

---

## Educational Outcome

Performance is influenced not only by access patterns but also by implementation quality.

Highly optimized runtime libraries often achieve throughput levels that are difficult to match with straightforward loop-based code.

# Phase 6 Findings

## Comparative Analysis

This phase consolidates results from all previous benchmarks.

The objective is to compare:

- Sequential access
- Strided access
- Random access
- Optimized library transfers

within a single report.

---

## Consolidated Results

```text
Sequential Read          2.52 GB/s
Sequential Write         1.29 GB/s
Sequential Read/Write    3.25 GB/s
Stride Best             4.12 GB/s
Stride Worst            0.79 GB/s
Random Read             0.33 GB/s
memcpy                 28.49 GB/s
```

---

## Best Case

```text
memcpy
28.49 GB/s
```

The optimized runtime-library implementation achieved the highest observed throughput.

---

## Worst Case

```text
Random Read
0.33 GB/s
```

The random benchmark produced the lowest observed throughput.

---

## Locality Effect

Comparison:

```text
Stride Best
vs
Random Read
```

```text
4.12 / 0.33
≈ 12.62x
```

This quantifies the benefit of locality.

---

## Overall Spread

```text
28.49 / 0.33
≈ 86x
```

The highest-performing benchmark delivered approximately 86 times more throughput than the lowest-performing benchmark.

---

## Educational Outcome

Memory performance can vary dramatically even when the same hardware is used.

Access patterns and implementation quality often dominate performance.

# Phase 7 & 8 Findings

## Reporting

The reporting phase consolidates benchmark observations into a concise bandwidth summary.

Reported:

- Best throughput
- Worst throughput
- Locality impact
- Overall performance spread

---

## Optimization Recommendations

Recommendations were generated from measured benchmark data.

Recommended Practices:

### Favor Contiguous Access

Sequential traversal consistently outperformed random access.

### Minimize Random Access

Random access produced:

```text
0.33 GB/s
```

the lowest throughput observed.

### Improve Cache-Line Utilization

Large strides reduced effective bandwidth.

### Use Optimized Runtime Routines

```text
memcpy
```

produced the highest measured throughput:

```text
29.96 GB/s
```

---

## Final Observation

The benchmark suite demonstrated that memory performance depends heavily on how memory is accessed.

Bandwidth variation exceeded:

```text
90x
```

using identical hardware.

# Testing Findings

## Strategy

The test suite separates deterministic correctness from timing-sensitive performance measurement.

Unit tests verify:

- Bandwidth formula behavior
- Invalid elapsed-time handling
- Benchmark metadata
- Bytes processed for each access pattern

This avoids asserting exact runtime or bandwidth values, which vary by hardware.

## Test Targets

- `test_report` validates bandwidth calculation
- `test_benchmarks` validates benchmark result structures and byte accounting

Run:

```bash
make test
```

Build and test:

```bash
make release
```

Clean build artifacts:

```bash
make clean
```

## Future Coverage

Additional tests could include:

- Allocation failure handling
- Stride suite best/worst selection
- Comparative-analysis division safeguards
- Random-index permutation correctness
- Large-allocation resource limits