# misscope

A cache miss analysis tool inspired by Cachegrind, Intel VTune, and modern performance-analysis tools.

## Overview

misscope analyzes memory-access traces and explains why cache misses occur. Rather than simply reporting hit and miss counts, it classifies misses and identifies memory-access patterns that impact performance.

## Goals

- Parse memory traces
- Simulate cache behavior
- Classify cache misses
- Measure working-set sizes
- Analyze reuse distances
- Detect cache hotspots
- Generate optimization recommendations

## Learning Objectives

- Cache architecture
- Locality of reference
- Cache miss taxonomy
- Working-set theory
- Performance engineering
- Memory access optimization

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Trace Parser
- [x] Phase 2 - Cache Model
- [x] Phase 3 - Miss Classification
- [x] Phase 4 - Working Set Analysis
- [x] Phase 5 - Reuse Distance Analysis
- [x] Phase 6 - Hotspot Detection
- [x] Phase 7 - Reporting
- [x] Phase 8 - Optimization Recommendations

## References

- CS:APP Chapter 6
- Cachegrind
- Intel VTune
- Linux perf

## Build

```bash
make
```

## Run

```bash
./build/misscope samples/sample_trace.txt
```

## Input format and model

The input is a text trace with one operation and hexadecimal address per line:

```text
R 0x1000
W 0x1004
```

`R` and `W` identify read and write accesses in the trace. The current cache
analysis is a simplified, fixed direct-mapped model; it is intended to teach
trace analysis, not reproduce a particular processor's cache hierarchy. The
tool processes a supplied trace and does not collect hardware events from a
running program.

### Trace Parsing

- Parse memory traces
- Parse read/write operations
- Parse hexadecimal addresses
- Store accesses for analysis

### Cache Simulation

- Direct-mapped cache model
- Valid-bit tracking
- Tag comparison
- Hit detection
- Miss detection
- Cache statistics

### Miss Classification

- Compulsory miss detection
- Conflict miss detection
- Miss breakdown reporting
- First-touch analysis
- Block history tracking

### Working Set Analysis

- Unique address tracking
- Unique block tracking
- Working-set measurement
- Cache-capacity analysis
- Cache-pressure estimation
- Risk assessment

### Reuse Distance Analysis

- Reuse detection
- Reuse-distance calculation
- Average reuse distance
- Maximum reuse distance
- Temporal locality scoring

### Hotspot Detection

- Address frequency tracking
- Cache block frequency tracking
- Hottest address identification
- Hottest block identification
- Access hotspot reporting

### Reporting

- Unified performance report
- Workload classification
- Analysis summary
- Consolidated profiler output
- End-to-end report generation

## Testing

Build and run the automated unit tests:

```bash
make test
```

The test suite includes:

- `test_parser`: validates trace loading, access counts, operation types, and hexadecimal addresses
- `test_cache`: validates cache initialization, hit detection, miss detection, and statistics counters

These tests cover the parser and cache core; they do not independently verify
every classifier, hotspot calculation, recommendation, or report field.

Run the build and test suite together:

```bash
make release
```

Remove build artifacts:

```bash
make clean
```

### Optimization Recommendations

- Workload assessment
- Cache optimization suggestions
- Locality improvement recommendations
- Working-set guidance
- Conflict-miss mitigation strategies

## Status

misscope v1.0 is complete.

Implemented analyses:

- Trace Parsing
- Cache Simulation
- Miss Classification
- Working Set Analysis
- Reuse Distance Analysis
- Hotspot Detection
- Reporting
- Optimization Recommendations