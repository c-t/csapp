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

*``text
Large Strides*Random Access
Cache Misses
```

Co*sequences:

- Reduced throughput
-*Increased latency
- Lower effectiv* bandwidth

---

## Optimization T*chniques

### Loop Unrolling

Redu*es loop overhead and improves inst*uction throughput.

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
