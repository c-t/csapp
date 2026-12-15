# TraceBack

A CS:APP Chapter 3 project that explores stack frame traversal and stack trace generation.

The goal is to understand how debuggers and crash handlers reconstruct call stacks from program execution state.

---

## Motivation

When a program crashes, debuggers often produce output similar to:

```text
main()
foo()
bar()
baz()
```

This information is reconstructed from stack frames and return addresses.

TraceBack explores the mechanisms behind stack unwinding.

---

## Current Status

✅ Phase 1 Complete - Frame Pointer Walker

---

## Phase Roadmap

### ✅ Phase 1 - Frame Pointer Walker

Walk frame pointer chains and display return addresses.

### ⬜ Phase 2 - Symbolized Backtrace

Convert return addresses into function names.

### ⬜ Phase 3 - Source Location Resolution

Map stack frames to source files and line numbers.

### ⬜ Phase 4 - Shared Library Stack Frames

Resolve frames originating from shared libraries.

### ⬜ Phase 5 - TraceBack Library API

Create reusable stack-trace APIs.

### ⬜ Phase 6 - Enhanced Trace Formatting

Produce debugger-style stack traces.

---

## Phase 1 Example

Output:

```text
Frame 0: 0x00005bd9a5012156
Frame 1: 0x00005bd9a5012166
Frame 2: 0x00005bd9a5012176
Frame 3: 0x00005bd9a5012186
```

---

## Concepts Learned

- Stack frames
- Frame pointers
- Return addresses
- Stack traversal
- Function call chains

---

## Build

```bash
make
```

Run:

```bash
./build/traceback
```