# CSAPP Learning Repository

This repository is a hands-on learning workspace for *Computer Systems: A
Programmer's Perspective* (CS:APP). It contains standalone tools, experiments,
and notes about how software interacts with processors, memory, and operating
systems.

## Projects

### Chapter 3: Machine-Level Representation

- [StackViz](ch03-MachineLevelRepresentation/stackviz) — inspect runtime stack
  frames, recursion, symbols, and source locations.
- [CallScope](ch03-MachineLevelRepresentation/callscope) — explore AMD64
  calling conventions, argument mapping, registers, and stack arguments.
- [MiniObjDump](ch03-MachineLevelRepresentation/miniobjdump) — inspect ELF
  headers, sections, symbols, and function machine code.

### Chapter 6: The Memory Hierarchy

- [bwbench](ch06-MemoryHierarchy/bwbench) — compare bandwidth across memory
  access patterns.
- [CacheSim](ch06-MemoryHierarchy/cachesim) — explore cache addressing,
  replacement, and locality.
- [cachevec](ch06-MemoryHierarchy/cachevec) — measure cache-aware vector
  operations, strides, and loop unrolling.
- [FalseShare](ch06-MemoryHierarchy/falseshare) — compare packed and padded
  counters in a multithreaded workload.
- [Massif](ch06-MemoryHierarchy/massif) — track heap usage over snapshots and
  attribute live bytes to contexts.
- [MemProf](ch06-MemoryHierarchy/memprof) — track allocations, peak usage,
  allocation sites, and leaks.
- [MemViz](ch06-MemoryHierarchy/memviz) — analyze address traces, locality,
  access patterns, and hot regions.
- [Misscope](ch06-MemoryHierarchy/misscope) — analyze cache behavior and
  access-trace patterns.
- [NUMALab](ch06-MemoryHierarchy/numalab) — investigate NUMA topology,
  placement, and local/remote memory performance.
- [transpose](ch06-MemoryHierarchy/transpose) — compare naive and blocked
  matrix transposition.

### Chapter 8: Exceptional Control Flow

- [minish](ch08-ExceptionalControlFlow/minish) — v1.0 foreground command
  shell for exploring parsing, process creation, execution, and built-ins.

### Chapter 9: Virtual Memory

- [AddrTx](ch09-VirtualMemory/addrtx) — decompose virtual addresses and inspect
  Linux process mappings.
- [PTSim](ch09-VirtualMemory/ptsim) — simulate x86-64 page-table indices and
  page walks.
- [TLBSim](ch09-VirtualMemory/tlbsim) — simulate TLB lookup, replacement,
  locality, and hit/miss behavior.

### Chapter 12: Concurrent Programming

- [pcqueue](ch12-ConcurrentProgramming/pcqueue) — v1.0 bounded
  producer-consumer queue with a runnable demo and exact-once concurrency
  tests.

## Build, run, and test

Each project is self-contained and has its own `Makefile`; there is no
repository-wide build or test command. Run commands from the project directory
and check that project's README for its supported targets and input format.
For example:

```bash
cd ch06-MemoryHierarchy/misscope
make
make test
./build/misscope samples/sample_trace.txt
```

## Interpreting experiments

Some programs analyze synthetic workloads or simulated hardware structures;
others depend on the host operating system and hardware. Benchmark results can
vary with the CPU, compiler, operating system, workload, and system load. Treat
recorded timings as observations from a particular run, not portable
performance guarantees. Each project's documentation describes its scope and
limitations.
