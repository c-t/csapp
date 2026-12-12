# Chapter 12: Concurrent Programming

This chapter's projects explore synchronization, shared state, and
parallel-work coordination through small, independently testable programs.
Each tool will be implemented phase by phase, with its own design and
validation notes.

## Planned tool sequence

1. [pcqueue](pcqueue/README.md) - bounded producer-consumer queue; Phase 0
   investigation is complete.
2. `threadpool`
3. `rwcache`
4. `deadlockd`
5. `conmap`
6. `parengine`
7. `dagsched`
8. `worksched`
9. `lfqueue`
10. `lfpool`

Only `pcqueue` is started. The remaining names record the intended order and
will be added as their phases begin.
