# Phase 0 Investigation

## Problem Statement

Matrix transpose is one of the classic examples used to demonstrate cache effects.

A naive transpose implementation often suffers from poor cache behavior because memory accesses occur in an order that does not align with how data is stored in memory.

---

# Matrix Storage

Matrices are typically stored in row-major order.

Example:

```text
1  2  3
4  5  6
7  8  9
```

Memory layout:

```text
1 2 3 4 5 6 7 8 9
```

Sequential row traversal benefits from spatial locality.

---

# Naive Transpose

Example:

```c
for (i = 0; i < N; i++)
{
    for (j = 0; j < N; j++)
    {
        dst[j][i] = src[i][j];
    }
}
```

Characteristics:

- Source accesses are cache friendly
- Destination accesses are cache unfriendly
- Produces cache misses
- Wastes cache bandwidth

---

# Blocked Transpose

Blocked transpose processes matrices in small tiles.

Example:

```text
8x8
16x16
32x32
```

Advantages:

- Better cache utilization
- Increased locality
- Fewer cache misses
- Improved throughput

---

# Existing Tools

## CS:APP Cache Lab

Teaches cache-aware matrix transpose optimization.

## BLAS

Uses blocking extensively.

## HPC Libraries

Rely heavily on cache-efficient memory access.

---

# Project Goals

transpose should answer:

- Why is naive transpose slow?
- How does blocking help?
- What block sizes work best?
- How does locality change?
- How much speedup is achieved?

## References

- Computer Systems: A Programmer's Perspective
- Intel Optimization Manual
- BLAS Documentation
- LAPACK Documentation

# transpose Design

## Architecture

```text
Matrix Generator
       |
       v
+----------------+
| Initialization |
+----------------+
       |
       v
+----------------+
| Naive          |
| Transpose      |
+----------------+
       |
       v
+----------------+
| Blocked        |
| Transpose      |
+----------------+
       |
       v
+----------------+
| Benchmark      |
| Engine         |
+----------------+
       |
       v
+----------------+
| Visualization  |
+----------------+
       |
       v
+----------------+
| Reporting      |
+----------------+
```

## Planned Components

### Matrix Generator

Responsibilities:

- Allocate matrices
- Initialize values
- Validate dimensions

### Naive Transpose

Responsibilities:

- Baseline implementation
- Correctness validation

### Blocked Transpose

Responsibilities:

- Tiled processing
- Cache-aware optimization

### Benchmark Engine

Responsibilities:

- Measure runtime
- Compare algorithms
- Calculate speedup

### Visualization

Responsibilities:

- Display access patterns
- Show cache behavior

### Reporting

Responsibilities:

- Summarize performance
- Present findings
- Generate recommendations

# Phase 1 Findings

## Matrix Representation

The project stores matrices using a contiguous block of memory.

Example:

```text
1  2  3  4
5  6  7  8
9 10 11 12
13 14 15 16
```

Internal layout:

```text
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16
```

This representation matches the row-major layout used by C.

---

## Why Contiguous Allocation?

Benefits:

- Better cache locality
- Simpler indexing
- Faster traversal
- Realistic performance characteristics

---

## Matrix Access Formula

Rows and columns are mapped into a linear array.

```text
Index = Row × Columns + Column
```

Example:

```text
matrix[2][3]

Index = 2 × 4 + 3
      = 11
```

---

## Observations

The chosen representation mirrors how matrices are commonly stored in:

- Scientific computing
- HPC libraries
- Numerical software
- Database engines

This makes later cache-performance experiments more realistic.

# Phase 2 Findings

## Matrix Transposition

Transpose exchanges rows and columns.

Original:

```text
1  2  3
4  5  6
7  8  9
```

Transposed:

```text
1  4  7
2  5  8
3  6  9
```

---

## Naive Algorithm

Implementation follows the classic approach:

```c
dst[j][i] = src[i][j];
```

This serves as the baseline implementation for all future optimizations.

---

## Access Patterns

### Source Matrix

Reads occur row-by-row.

```text
Sequential
Contiguous
Cache Friendly
```

### Destination Matrix

Writes occur column-by-column.

```text
Strided
Non-Contiguous
Cache Unfriendly
```

---

## Why Performance Suffers

Although reads have excellent spatial locality:

```text
src[i][j]
```

writes:

```text
dst[j][i]
```

jump through memory.

As matrix size increases:

- Cache misses increase
- Memory bandwidth usage rises
- Performance degrades

---

## Motivation for Blocking

Blocked transpose attempts to keep active data within cache.

Expected benefits:

- Fewer cache misses
- Better locality
- Higher throughput

These optimizations will be explored in later phases.

# Phase 3 Findings

## Why Benchmark?

Performance optimization requires measurement.

Before introducing cache-aware optimizations, a baseline must be established.

The benchmark engine measures the performance of the naive transpose implementation.

---

## Benchmark Metrics

### Execution Time

Total elapsed time required to perform repeated transpose operations.

Measured in:

```text
Seconds
```

---

### Throughput

Amount of work completed per second.

Formula:

```text
Throughput =
Processed Elements / Time
```

Units:

```text
Elements per second
```

---

## Sample Benchmark

Configuration:

```text
Matrix Size : 512 x 512
Iterations  : 100
```

Results:

```text
Elements         : 26,214,400
Elapsed Time     : 0.223628 sec
Throughput       : 117,223,037 elements/sec
```

---

## Observations

The benchmark establishes the baseline against which future optimizations will be measured.

All future transpose implementations should be compared against this reference result.

---

## Importance

Without benchmarking it is impossible to determine:

- Whether an optimization helps
- How much improvement occurred
- Which optimization is best

# Phase 4 Findings

## Blocking and Tiling

Blocking partitions a matrix into smaller regions that better fit within cache.

Instead of processing an entire matrix at once:

```text
+------------------------+
| Entire Matrix          |
+------------------------+
```

the matrix is processed as:

```text
+----+----+
| B1 | B2 |
+----+----+
| B3 | B4 |
+----+----+
```

where each tile remains cache-resident longer.

---

## Cache Locality

### Naive Transpose

Source access:

```text
Sequential
Cache Friendly
```

Destination access:

```text
Strided
Cache Unfriendly
```

---

### Blocked Transpose

Source access:

```text
Localized
```

Destination access:

```text
Localized
```

Benefits:

- More cache reuse
- Fewer cache misses
- Reduced bandwidth pressure

---

## Benchmark Results

Naive:

```text
Elapsed Time : 0.217821 sec
Throughput   : 120348143 elements/sec
```

Blocked:

```text
Elapsed Time : 0.061882 sec
Throughput   : 423621898 elements/sec
```

---

## Performance Gain

```text
Speedup : 3.52x
```

This confirms that memory-access patterns alone can dramatically affect performance without changing algorithmic complexity.

---

## Key Observation

Both implementations perform:

```text
O(N²)
```

work.

The improvement comes entirely from:

```text
Better cache behavior
```

# Phase 5 Findings

## Block Size Exploration

Cache blocking improves performance, but performance depends heavily on tile size.

The optimal tile size is influenced by:

- Cache-line size
- L1 cache capacity
- L2 cache capacity
- Memory bandwidth
- CPU architecture

---

## Benchmark Results

```text
Block      Time(s)      Speedup
--------------------------------
4          0.070409     2.89x
8          0.062464     3.25x
16         0.062567     3.25x
32         0.125049     1.63x
64         0.146904     1.38x
```

---

## Best Block Size

```text
8x8
```

produced the fastest execution time.

---

## Observations

Small tiles improve locality.

Large tiles eventually exceed cache-friendly working-set sizes and lose performance.

The results demonstrate that cache-aware optimization requires tuning rather than relying on a single universal configuration.

# Phase 6 Findings

## Memory Access Visualization

Performance improvements are easier to understand when access patterns can be visualized.

This phase illustrates the traversal order used by both transpose implementations.

---

## Naive Access Pattern

Traversal:

```text
(0,0) (0,1) (0,2) (0,3)
(1,0) (1,1) (1,2) (1,3)
(2,0) (2,1) (2,2) (2,3)
(3,0) (3,1) (3,2) (3,3)
```

Characteristics:

- Sequential traversal
- Good source locality
- Poor destination locality

---

## Blocked Access Pattern

Traversal:

```text
Block [0,0]
Block [0,2]
Block [2,0]
Block [2,2]
```

Characteristics:

- Localized accesses
- Improved cache reuse
- Reduced working-set pressure

---

## Observations

The blocked algorithm processes smaller regions before moving on.

This keeps active data in cache longer and explains the speedup observed during benchmarking.

Visualization confirms the locality improvements responsible for the performance gain.

# Phase 7 Findings

## Performance Reporting

Raw benchmark numbers are useful but difficult to interpret at scale.

Performance reports aggregate measurements into a concise summary.

---

## Report Goals

Provide answers to:

- Which implementation is faster?
- What speedup was achieved?
- Which block size performed best?
- Why did the optimization help?

---

## Reported Metrics

### Runtime

Execution time of each implementation.

### Throughput

Processed matrix elements per second.

### Speedup

Relative performance improvement.

Formula:

```text
Speedup =
Naive Runtime / Blocked Runtime
```

### Best Block Size

Fastest block configuration identified during exploration.

---

## Sample Results

```text
Naive Runtime   : 0.200991 sec
Blocked Runtime : 0.064507 sec

Speedup         : 3.12x
Best Block Size : 8
```

---

## Observations

Performance reporting converts benchmark data into actionable information.

Rather than reviewing multiple tables, users can focus on a concise summary of the most important findings.

# Testing Findings

## Test Strategy

Transpose uses standalone C assertion tests for deterministic matrix correctness.

The test suite covers:

- Rectangular matrix dimensions
- Naive transpose values
- Blocked transpose values
- Blocked output equivalence across block sizes

## Test Commands

Run all tests:

```bash
make test
```

Build the application and run tests:

```bash
make release
```

Remove generated binaries:

```bash
make clean
```

## Test Binaries

- `test_matrix` creates a 3x4 matrix and verifies both transpose implementations produce the expected 4x3 result.
- `test_blocked` compares blocked transposes for block sizes 1 through 8 with the naive result on a 5x7 matrix.

## Future Coverage

Additional tests could cover:

- Invalid matrix dimensions
- Allocation failures
- Large matrices
- Benchmark result initialization
- Block-size exploration edge cases
- Report formatting

---

# Phase 8 Findings

## Optimization Recommendations

The final phase converts benchmark and locality observations into optimization guidance.

---

## Recommended Configuration

```text
Block Size : 8
```

This produced the strongest benchmark result on the test system.

---

## Optimization Guidelines

### Cache Blocking

Use tile-based traversal instead of naïve traversal.

Benefits:

- Better locality
- Increased cache reuse
- Reduced memory traffic

### Block Size Selection

Avoid assuming larger blocks are better.

Empirical measurements showed:

```text
8x8 and 16x16
```

were significantly better than:

```text
32x32 and 64x64
```

### Benchmarking

Always measure performance on target hardware.

Optimal parameters depend on:

- Cache hierarchy
- Processor architecture
- Memory subsystem

---

## Project Conclusion

Transpose performance is heavily influenced by memory-access patterns.

Cache-aware programming can provide substantial performance gains while preserving the underlying algorithm.