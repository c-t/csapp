# Phase 0 Investigation

## Problem Statement

Modern processors can execute arithmetic operations much faster than data can be delivered from memory.

As a result, vector-operation performance is often limited by memory behavior rather than computation.

---

## Vector Operations

Common vector kernels include:

### Vector Addition

```c
c[i] = a[i] + b[i];
```

### Vector Scaling

```c
a[i] *= scalar;
```

### Dot Product

``*c
sum +=*a[i] * b[i];
```

---

## Memory L*cality

Vector performance depends*heavily on locality.

###*Good Locality

```text
Sequential *ccess*Contiguous Memory
High Cache Reuse*```

Advantages:

- High bandwidth*- Effective prefetching
- Better t*roughput

---

### Poor Locality

```text
Large Strides Random Access
Cache Misses
```

Consequences:

- Reduced throughput
- Increased latency
- Lower effective bandwidth

---

## Optimization Techniques

### Loop Unrolling

Reduces loop overhead and improves inst*uction throughput.

### Cache Bloc*ing

Processes data in cache-frien*ly chunks.

### SIMD Vectorization*
Processes multiple elements per i*struction.

---

## Existing Tools*
### BLAS

Highly optimized vector*and matrix kernels.

### STREAM

M*asures memory bandwidth.

### Inte* VTune

Analyzes vectorization and*memory behavior.

---

## Project Goals

cachevec should answer:

- How does locality affect vector performance?
- How do stride sizes affect throughput?
- How much does loop unrolling help?
- What optimizations provide the greatest benefit?


# Phase 1 Findings

## Vector Representation

The project stores vectors in contiguous memory.

Example:

```text
1.0 2.0 3.0 4.0 5.0 6.0 7.0 8.0
```

Memory Layout:

```text
[data0][data1][data2][data3]...
```

This representation matches the layout expected by high-performance vector-processing libraries.

---

## Why Contiguous Storage?

Advantages:

- Excellent spatial locality
- Cache-friendly traversal
- Efficient prefetching
- SIMD-friendly organization

---

## Sequential Initialization

Initialization follows:

```c
vector[i] = i + 1;
```

Result:

```text
1.0 2.0 3.0 4.0 ...
```

This produces predictable test data for validation and benchmarking.

---

## Observations

The vector abstraction provides the foundation required for:

- Vector addition
- Scaling operations
- Dot products
- Throughput experiments
- Locality analysis

# Phase 2 Findings

## Vector Kernels

Three foundational vector kernels were implemented.

These kernels are representative of workloads used throughout:

- BLAS
- Scientific Computing
- Machine Learning
- Numerical Analysis

---

## Vector Addition

Operation:

```c
c[i] = a[i] + b[i];
```

Example:

```text
1 2 3 4
+
1 2 3 4
=
2 4 6 8
```

Characteristics:

- Streaming reads
- Streaming writes
- Cache friendly

---

## Vector Scaling

Operation:

```c
a[i] *= scalar;
```

Example:

```text
1 2 3 4
× 2
=
2 4 6 8
```

Characteristics:

- Single-vector traversal
- High locality
- Simple workload

---

## Dot Product

Operation:

```c
sum += a[i] * b[i];
```

Example:

```text
[2 4 6 8]
·
[1 2 3 4]
=
60
```

Characteristics:

- Read-heavy workload
- No output vector
- Common benchmark kernel

---

## Validation

Results:

```text
Vector Add  : Correct
Vector Scale: Correct
Dot Product : 60.00
```

---

## Observations

The implemented kernels provide realistic workloads for future benchmarking and optimization phases.

# Phase 3 Findings

## Benchmark Engine

The benchmark engine measures the performance characteristics of vector kernels.

Metrics include:

- Runtime
- Operations per second
- Effective bandwidth

---

## Vector Add

Measured:

```text
395,430,907 ops/sec
8.84 GB/s
```

Characteristics:

- Two input streams
- One output stream
- Memory intensive

---

## Vector Scale

Measured:

```text
437,568,489 ops/sec
3.26 GB/s
```

Characteristics:

- Single vector traversal
- Lowest bandwidth demand
- Highest operation rate

---

## Dot Product

Measured:

```text
398,252,904 ops/sec
5.93 GB/s
```

Characteristics:

- Reduction workload
- Two input streams
- No output vector

---

## Observations

Bandwidth and operation rate are not necessarily correlated.

Vector Scale achieved the highest operation rate, while Vector Add achieved the highest measured bandwidth.

This highlights the difference between computational throughput and memory throughput.

# Phase 5 Findings

## Loop Unrolling

Loop unrolling reduces control overhead by processing multiple elements per iteration.

The goal is to reduce:

- Branch instructions
- Loop bookkeeping
- Instruction dependencies

---

## Results

```text
Baseline  : 395,926,613 ops/sec
Unroll ×2 : 431,686,853 ops/sec
Unroll ×4 : 452,278,482 ops/sec
Unroll ×8 : 479,851,364 ops/sec
```

Bandwidth:

```text
Baseline  : 8.85 GB/s
Unroll ×2 : 9.65 GB/s
Unroll ×4 : 10.11 GB/s
Unroll ×8 : 10.73 GB/s
```

---

## Speedup

Relative to baseline:

```text
Unroll ×2 ≈ 1.09x
Unroll ×4 ≈ 1.14x
Unroll ×8 ≈ 1.21x
```

---

## Observations

All unrolled versions outperformed the baseline implementation.

Unroll ×8 produced the strongest result.

The performance gains suggest that loop overhead remains a measurable component of kernel execution time.

---

## Educational Outcome

Performance optimization is not limited to memory locality.

Instruction scheduling and loop structure can also contribute meaningful improvements.

# Phase 6 Findings

## Comparative Analysis

This phase combines the results of earlier experiments to determine which optimization strategy produced the greatest performance benefit.

---

## Baseline

Vector Add:

```text
8.85 GB/s
```

---

## Locality Optimization

Best Stride:

```text
7.98 GB/s
```

Worst Stride:

```text
0.90 GB/s
```

Impact:

```text
7.98 / 0.90
≈ 8.87x
```

---

## Loop Unrolling Optimization

Baseline:

```text
8.85 GB/s
```

Best Unrolled Kernel:

```text
10.73 GB/s
```

Impact:

```text
10.73 / 8.85
≈ 1.21x
```

---

## Comparison

```text
| Optimization | Improvement |
|--------------|-------------|
| Locality | 8.87x |
| Loop Unrolling | 1.21x |
```

---

## Observations

Both optimizations improved performance.

However, locality had a substantially greater effect than instruction-level optimization.

---

## Educational Outcome

The experiment demonstrates a fundamental performance-engineering principle:

```text
Optimize memory behavior first.
Optimize instruction throughput second.
```

Large improvements generally come from improving data movement rather than reducing arithmetic overhead.