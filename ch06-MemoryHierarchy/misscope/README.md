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
- [ ] Phase 5 - Reuse Distance Analysis
- [ ] Phase 6 - Hotspot Detection
- [ ] Phase 7 - Reporting
- [ ] Phase 8 - Optimization Recommendations

## Features Roadmap

### Phase 0
- Investigation
- Documentation
- Project planning

### Phase 1
- Trace parser

### Phase 2
- Cache simulation engine

### Phase 3
- Miss classification

### Phase 4
- Working-set analysis

### Phase 5
- Reuse-distance analysis

### Phase 6
- Hotspot detection

### Phase 7
- Reporting engine

### Phase 8
- Optimization recommendations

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