# SymResolve

A CS:APP Chapter 3 project for exploring ELF symbol tables and understanding how tools such as gdb, perf, addr2line, and crash dump analyzers convert machine addresses into human-readable symbol names.

---

## Motivation

When a program crashes, profilers collect samples, or debuggers hit breakpoints, the machine only knows memory addresses.

Example:

```text
0x000000000000116a
```

Humans prefer:

```text
main()
```

or

```text
main+0x5
```

To perform this translation, system tools rely on symbol information stored within ELF executables.

SymResolve is a learning project that explores how this process works.

---

## Learning Objectives

After completing this project, you should understand:

- ELF symbol tables
- ELF string tables
- Function symbol representation
- Address-to-symbol translation
- Symbol lookup techniques
- Shared library symbols
- Debugging and profiling foundations

The concepts learned here are used extensively by:

- gdb
- objdump
- nm
- addr2line
- perf
- backtrace()
- Linux crash handlers

---

## Project Roadmap

### Phase 1 - Symbol Table Explorer ✅

Implemented:

- ELF validation
- Symbol table discovery
- String table discovery
- Symbol extraction
- Function symbol listing

Example:

```bash
./build/symresolve ./build/testprog
```

Output:

```text
Address            Size       Type       Name
-------------------------------------------------------------
0x0000000000001149 15         FUNC       foo
0x0000000000001158 18         FUNC       bar
0x000000000000116a 44         FUNC       main
```

---

### Phase 2 - Address Resolution ✅

Goal:

Translate an instruction address into its nearest symbol.

Example:

```bash
./build/symresolve ./build/testprog 0x116f
```

Expected:

```text
main+0x5
```

---

### Phase 3 - Symbol Database ✅

Goal:

Build efficient in-memory symbol lookup structures.

Topics:

- Symbol indexing
- Binary search
- Fast lookup

---

### Phase 4 - C++ Demangling ✅

Goal:

Convert mangled C++ symbols into readable names.

Example:

```text
_Z3foov
```

becomes

```text
foo()
```

---

### Phase 5 - Source Mapping ✅

Goal:

Map addresses back to source locations.

Example:

```text
main+0x7
testprog.c:15
```

---

### Phase 6 - Shared Library Resolution ✅

Goal:

Resolve symbols located inside shared libraries.

Examples:

```text
printf()
malloc()
free()
```

---

## Project Structure

```text
symresolve/
├── build/
├── docs/
│   ├── design.md
│   ├── investigation.md
│   └── notes.md
├── include/
│   ├── common.h
│   ├── demangle.h
│   ├── elf_reader.h
│   ├── shared_libs.h
│   ├── source_info.h
│   └── symbols.h
├── src/
│   ├── main.c
│   ├── elf_reader.c
│   ├── demangle.cpp
│   ├── shared_libs.c
│   ├── source_info.c
│   └── symbols.c
├── tests/
│   ├── testprog.c
│   └── testcpp.cpp
├── Makefile
└── README.md
```

---

## Building

Build SymResolve:

```bash
make
```

Build test executable:

```bash
make testprog
```

---

## Running

Display symbols:

```bash
./build/symresolve ./build/testprog
```

---

## Example Output

```text
Address            Size       Type       Name
-------------------------------------------------------------
0x0000000000001060 38         FUNC       _start
0x0000000000001149 15         FUNC       foo
0x0000000000001158 18         FUNC       bar
0x000000000000116a 44         FUNC       main
```

---

## Key Discoveries from Phase 1

### Program Execution Does Not Start At main()

A major finding while exploring ELF symbols:

```text
Kernel
   |
   v
_start
   |
   v
__libc_start_main
   |
   v
main
```

The kernel transfers control to `_start`, not directly to `main()`.

---

### Executables Contain More Than User Code

The final executable contains:

```text
Application Code
    +
Compiler Runtime
    +
CRT Startup Code
    +
glibc Support Code
```

As a result, symbols such as:

```text
_start
_init
_fini
frame_dummy
```

also appear within the symbol table.

---

## Related Documentation

- docs/design.md
- docs/investigation.md
- docs/notes.md

---

## Status

## Current Status

✅ Phase 1 Complete - Symbol Table Explorer

✅ Phase 2 Complete - Address Resolution

---

## Phase 2 - Address Resolution

Phase 2 extends the symbol table explorer by adding address-to-symbol resolution.

Given an instruction address, SymResolve identifies the function that owns the address and calculates the offset within the function.

Example:

```bash
./build/symresolve ./build/testprog 0x115d
```

Output:

```text
bar+0x5
```

Another example:

```bash
./build/symresolve ./build/testprog 0x116f
```

Output:

```text
main+0x5
```

Invalid addresses are detected:

```bash
./build/symresolve ./build/testprog 0x2000
```

Output:

```text
Address not found
```

---

## Phase 3 - Symbol Indexing and Fast Lookup

Phase 3 improves resolver performance by introducing symbol sorting and binary search.

Previous implementation:

```text
Address
    ↓
Linear Search
    ↓
O(N)
```

Current implementation:

```text
Address
    ↓
Binary Search
    ↓
O(log N)
```

### Features Added

- Symbol sorting by address
- Binary search lookup
- Symbol database statistics

Example:

```bash
./build/symresolve ./build/testprog
```

Output:

```text
Symbols Loaded : 13
Lookup Method  : Binary Search
```

### Benefits

Binary search significantly improves lookup performance when dealing with large executables containing thousands of symbols.

---

## Phase 4 - C++ Symbol Demangling

Phase 4 adds support for translating mangled C++ symbols into human-readable names.

C++ supports:

- Function overloading
- Classes
- Namespaces
- Templates

To uniquely identify these entities, the compiler stores mangled names within the ELF symbol table.

Example:

```text
_Z6squarei
```

becomes:

```text
square(int)
```

Another example:

```text
_ZN4Math10Calculator3addEii
```

becomes:

```text
Math::Calculator::add(int, int)
```

---

### Validation

Raw symbol:

```bash
nm build/testcpp | grep add
```

Output:

```text
_ZN4Math10Calculator3addEii
_ZN4Math10Calculator3addEdd
_ZN4Math10Calculator3addEiii
```

SymResolve output:

```text
Math::Calculator::add(int, int)
Math::Calculator::add(double, double)
Math::Calculator::add(int, int, int)
```

---

### Features Added

- C++ symbol demangling
- Overload differentiation
- Class and namespace reconstruction
- Human-readable symbol display

---

## Phase 5 - Source Location Resolution

Phase 5 extends address resolution by mapping machine addresses back to source code locations.

The project now supports:

```text
Address
    ↓
Function
    ↓
Source File
    ↓
Line Number
```

This functionality is similar to the Linux utility:

```bash
addr2line
```

---

### Example

Input:

```bash
./build/symresolve build/testcpp 0x257a
```

Output:

```text
Math::Calculator::add(int, int)+0x0
Source : tests/testcpp.cpp:9
```

---

### Features Added

- Source file resolution
- Line number resolution
- addr2line integration
- Symbol-to-source correlation

---

## Phase 6 - Shared Library Resolution

Phase 6 completes SymResolve by adding visibility into the dynamic linking environment of an executable.

Modern executables rarely contain all required code internally.

Instead:

```text
Executable
      ↓
Dynamic Linker
      ↓
Shared Libraries
      ↓
Resolved Symbols
```

Phase 6 displays the shared libraries required by an executable using:

```bash
ldd
```

---

### Example

```bash
./build/symresolve build/testcpp
```

Output:

```text
Shared Libraries
-------------------------
	linux-vdso.so.1 (0x00007a8a455db000)
	libstdc++.so.6 => /usr/lib/x86_64-linux-gnu/libstdc++.so.6 (0x00007a8a45200000)
	libgcc_s.so.1 => /usr/lib/x86_64-linux-gnu/libgcc_s.so.1 (0x00007a8a45250000)
	libc.so.6 => /usr/lib/x86_64-linux-gnu/libc.so.6 (0x00007a8a45200000)
	libm.so.6 => /usr/lib/x86_64-linux-gnu/libm.so.6 (0x00007a8a45ada000)
	/lib64/ld-linux-x86-64.so.2 (0x00007a8a455dd000)
```

---

### Features Added

- Shared library discovery
- Dynamic linking visibility
- Runtime dependency reporting

---

## SymResolve Complete

SymResolve now supports:

```text
ELF Symbol Extraction
        ↓
Address Resolution
        ↓
Binary Search Lookup
        ↓
C++ Demangling
        ↓
Source Mapping
        ↓
Shared Library Discovery
```

This concludes the SymResolve project.
