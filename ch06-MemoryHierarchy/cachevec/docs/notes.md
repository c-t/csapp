# Development Notes

## Phase 0

Project initialized.

### Objectives

- Investigate vector-processing performance
- Define project architecture
- Establish roadmap
- Identify optimization opportunities

### Key Questions

- How strongly does locality affect throughput?
- Which stride sizes are most efficient?
- How much benefit does loop unrolling provide?
- Which vector kernels are bandwidth bound?

### Future Ideas

- SIMD implementations
- Prefetch experiments
- Multi-threaded vector kernels
- CSV export
- Graph generation

# Phase 1 Completion Notes

## Accomplishments

Implemented vector infrastructure.

Features:

- Vector abstraction
- Dynamic allocation
- Dynamic cleanup
- Sequential initialization
- Vector printing

---

## Validation

Generated vector:

```text
1.00 2.00 3.00 4.00
5.00 6.00 7.00 8.00
```

Output matched expected initialization.

---

## Observations

All vector data is stored contiguously.

This layout maximizes cache friendliness and forms the basis for later vector kernels.

---

## Lessons Learned

Memory layout matters before optimization begins.

A clean vector abstraction simplifies later benchmarking and optimization work.

---

## Next Phase

Phase 2 - Basic Vector Operations

Goals:

- Vector Add
- Vector Scale
- Dot Product
- Correctness validation