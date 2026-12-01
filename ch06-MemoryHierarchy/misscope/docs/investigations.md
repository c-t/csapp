# Phase 0 Investigation

## Problem Statement

Performance bottlenecks often originate from inefficient memory-access patterns. Traditional cache simulators report hit and miss counts but do not explain why misses occur.

misscope aims to bridge that gap by classifying cache misses and identifying root causes.

---

# The 3C Model

## Compulsory Misses

Also known as cold misses.

A compulsory miss occurs when data is accessed for the first time.

Example:

```c
for (int i = 0; i < N; i++)
    sum += a[i];
```

Each cache line must be loaded at least once.

Characteristics:

- Unavoidable
- First-touch behavior
- Common in streaming workloads

---

## Capacity Misses

A capacity miss occurs when the working set exceeds cache capacity.

Example:

```c
int huge_array[10000000];
```

Characteristics:

- Cache too small
- Poor temporal locality
- Working-set pressure

---

## Conflict Misses

A conflict miss occurs when multiple addresses compete for the same cache set.

Example:

```text
A -> Set 3
B -> Set 3
C -> Set 3
```

Characteristics:

- Set-associativity limitation
- Data-layout issue
- Often reducible by padding

---

# Existing Tools

## Cachegrind

Provides cache simulation and performance statistics.

Key Idea:

- Track cache hits and misses
- Profile memory behavior

---

## Intel VTune

Advanced performance-analysis platform.

Key Idea:

- Detect performance bottlenecks
- Analyze memory subsystem behavior

---

## Linux perf

Low-level hardware performance monitoring.

Key Idea:

- Collect PMU events
- Measure cache behavior

---

# Project Goals

misscope should answer:

- Why are misses occurring?
- Which addresses cause misses?
- Is locality poor?
- Is the working set too large?
- What optimizations are possible?

---

# References

- Computer Systems: A Programmer's Perspective
- Intel VTune Documentation
- Valgrind Cachegrind
- Linux perf Documentation

# Phase 1 Findings

## Memory Trace Format

misscope uses a simple trace format:

```text
R 0x1000
W 0x2000
R 0x3000
```

Where:

- R = Read
- W = Write
- Address = Memory location accessed

## Parsing Requirements

The parser must:

- Read trace files sequentially
- Extract access type
- Extract addresses
- Validate input records
- Store accesses for later analysis

## Future Consumers

Parsed traces will be used by:

- Cache simulator
- Miss classifier
- Working-set analyzer
- Reuse-distance analyzer

# Phase 2 Findings

## Direct-Mapped Cache

The first cache model implemented in misscope is a direct-mapped cache.

Each memory block maps to exactly one cache set.

```text
Set = Block Address % Number Of Sets
Tag = Block Address / Number Of Sets
```

Advantages:

- Simple implementation
- Fast lookup
- Easy to visualize

Disadvantages:

- Susceptible to conflict misses
- Poor utilization under some access patterns

---

## Address Decomposition

Given:

```text
Cache Line Size = 64 bytes
Sets            = 64
```

For address:

```text
0x1000
```

Compute:

```text
Block Number = Address / 64
Set Index    = Block % 64
Tag          = Block / 64
```

---

## Observed Behavior

Sample trace:

```text
0x1000
0x2000
0x3000
```

All map to:

```text
Set 0
```

Result:

```text
Conflict behavior observed
Repeated evictions occurred
```

This sample trace will be useful for Phase 3 miss classification.

# Phase 3 Findings

## Miss Classification

Raw miss counts alone do not explain performance problems.

Example:

```text
Misses = 5
```

This does not reveal whether the misses are:

- First-time accesses
- Cache-capacity problems
- Set conflicts

---

## Compulsory Misses

A compulsory miss occurs when a cache block is accessed for the first time.

Example:

```text
R 0x1000
```

First access:

```text
Compulsory Miss
```

Characteristics:

- Unavoidable
- Required to bring data into cache

---

## Conflict Misses

A conflict miss occurs when a previously-seen block was evicted because another block mapped to the same set.

Example:

```text
0x1000 -> Set 0
0x2000 -> Set 0
0x3000 -> Set 0
```

Direct-mapped cache:

```text
Mutual eviction occurs
```

Result:

```text
Conflict Miss
```

---

## Capacity Misses

Not implemented in Phase 3.

Planned for Phase 4 using:

- Working-set analysis
- Cache-pressure estimation

# Phase 4 Findings

## Working Set Analysis

Working-set analysis estimates the amount of actively referenced memory.

A workload's working set is often a stronger predictor of scalability than raw cache-hit statistics.

---

## Metrics Collected

### Unique Addresses

Number of distinct addresses observed in the trace.

### Unique Blocks

Number of distinct cache blocks referenced.

### Working Set Size

Computed as:

```text
Working Set Size =
Unique Blocks × Cache Line Size
```

### Pressure Ratio

Computed as:

```text
Pressure Ratio =
Working Set Size / Cache Capacity
```

---

## Sample Trace Results

```text
Unique Addresses : 8
Unique Blocks    : 3
Working Set      : 192 bytes
Cache Capacity   : 4096 bytes
Pressure Ratio   : 0.05
Risk             : LOW
```

---

## Observations

The sample trace exhibits conflict misses despite a very small working set.

This demonstrates that:

- Conflict misses and capacity misses are different problems.
- A workload can fit entirely inside cache and still perform poorly due to mapping conflicts.


# Phase 5 Findings

## Reuse Distance Analysis

Reuse distance measures how much work occurs between two references to the same cache block.

It is a practical approximation of temporal locality.

---

## Example

Access Pattern:

```text
A B C A
```

Distance:

```text
2
```

because two accesses occur between the references to A.

---

## Temporal Locality

Workloads with:

```text
Small Reuse Distances
```

typically exhibit:

- Better cache utilization
- Higher hit rates
- Better overall performance

Workloads with:

```text
Large Reuse Distances
```

typically exhibit:

- Poor temporal locality
- Increased cache pressure
- More cache misses

---

## Sample Trace Results

```text
Reuse Count      : 7
Average Distance : 0.71
Maximum Distance : 3
Locality Score   : EXCELLENT
```

---

## Observations

The sample trace repeatedly accesses the same cache blocks within a short period.

This produces:

- High temporal locality
- Small reuse distances
- Excellent locality scores

These observations are consistent with the previously observed cache hit rate.

# Phase 6 Findings

## Hotspot Detection

Not all memory accesses contribute equally to performance.

Many real-world applications spend a large percentage of execution time repeatedly accessing a relatively small set of addresses.

Hotspot analysis helps identify these frequently accessed regions.

---

## Address Hotspots

An address hotspot is a memory location that appears frequently within the trace.

Benefits of identifying address hotspots:

- Targeted optimization
- Data-layout improvements
- Better locality analysis

---

## Cache Block Hotspots

A cache-block hotspot represents a frequently accessed cache line.

Benefits:

- Understand locality patterns
- Identify cache-sensitive data
- Focus optimization efforts

---

## Sample Trace Results

```text
Hottest Address : 0x0000000000001000
Address Accesses: 2

Hottest Block   : 64
Block Accesses  : 5
```

---

## Observations

The majority of accesses occur within cache block 64.

This is consistent with previous observations:

- Excellent locality score
- Small reuse distances
- High cache-line reuse

Hotspot analysis confirms that a small number of cache blocks dominate trace activity.

# Phase 7 Findings

## Reporting Layer

A profiler is only useful if analysis results are presented clearly.

The reporting layer consolidates results from all previous phases into a structured summary.

---

## Goals

The reporting system should:

- Summarize workload characteristics
- Present completed analyses
- Act as a central entry point for results
- Prepare for recommendation generation

---

## Workload Classification

Current classification uses trace size.

Example categories:

```text
Small
Medium
Large
```

This provides quick context before reviewing detailed metrics.

---

## Report Structure

```text
Performance Report
    |
    +-- Workload Summary
    +-- Cache Analysis
    +-- Miss Analysis
    +-- Working Set Analysis
    +-- Locality Analysis
    +-- Hotspot Analysis
```

---

## Observations

A consolidated report makes trend identification significantly easier than reviewing individual analysis modules independently.

This phase establishes the framework for automated performance recommendations in Phase 8.

---

# Testing Findings

## Test Strategy

Misscope uses standalone C test binaries with the existing `assert` framework.

The tests isolate deterministic components:

- Trace parsing and storage
- Direct-mapped cache behavior

This keeps tests fast and makes failures easy to associate with a specific implementation module.

## Test Targets

The Makefile provides:

- `make test` to build and run all test binaries
- `make release` to build the application and run tests
- `make clean` to remove generated build artifacts

## Parser Coverage

`test_parser` verifies:

- Successful loading of `samples/sample_trace.txt`
- The expected access count
- Read and write operation types
- Hexadecimal address parsing

## Cache Coverage

`test_cache` verifies:

- Cache initialization
- Compulsory misses
- Cache hits within a cache line
- Miss and hit counters

## Future Test Coverage

Additional tests should cover:

- Miss classification
- Working-set calculations
- Reuse-distance analysis
- Hotspot detection
- Report generation
- Invalid trace input and parser error handling

---

# Phase 8 Findings

## Optimization Recommendations

Analysis alone is not sufficient.

A useful performance tool should also provide guidance on how identified issues can be addressed.

---

## Recommendation Categories

### Cache Layout

Examples:

- Improve data locality
- Group related data
- Reduce cache-line conflicts

### Temporal Locality

Examples:

- Reuse data sooner
- Reduce reuse distances
- Minimize unnecessary traversals

### Working Set Size

Examples:

- Reduce active data footprint
- Apply blocking techniques
- Process data in smaller chunks

### Conflict Misses

Examples:

- Data structure padding
- Layout restructuring
- Increased associativity

---

## Sample Recommendations

```text
Review cache hotspot regions
Keep frequently reused data close together
Minimize reuse distance
Monitor working-set growth
Investigate conflict misses
```

---

## Observations

The recommendation engine transforms collected metrics into actionable guidance.

This makes misscope more useful as an educational and optimization-focused tool.