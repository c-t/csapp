# SymResolve Notes

## Project

SymResolve

CS:APP Chapter 3 - Machine-Level Representation

---

## Current Status

Phase 1 Complete

---

## Implemented Features

### ELF Validation

Implemented:

```c
validate_elf()
```

Checks:

- ELF magic bytes
- ELF file format validity

---

### Symbol Table Discovery

Implemented support for:

```text
.symtab
```

---

### String Table Discovery

Implemented support for:

```text
.strtab
```

---

### Symbol Extraction

Implemented:

- Symbol traversal
- Function filtering
- Symbol storage

Using:

```c
ELF64_ST_TYPE()
```

to identify:

```text
STT_FUNC
```

symbols.

---

### Symbol Reporting

Displays:

- Address
- Size
- Type
- Name

for discovered function symbols.

---

## Build Commands

Build project:

```bash
make
```

Build test program:

```bash
make testprog
```

Run:

```bash
./build/symresolve ./build/testprog
```

---

## Concepts Learned

### Symbol Tables

Symbol tables map:

```text
Function Name
      |
      v
Address
```

Example:

```text
foo  -> 0x1149
bar  -> 0x1158
main -> 0x116a
```

---

### ELF Symbol Entry

Representation:

```c
Elf64_Sym
```

Important fields:

```c
st_name
st_value
st_size
st_info
```

---

### Program Startup

Discovered startup path:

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

Program execution begins at _start and not at main().

---

## Next Phase

Phase 2: Address Resolution

Goal:

```text
Address
      |
      v
Nearest Symbol
      |
      v
Symbol + Offset
```

Example:

```bash
./build/symresolve ./build/testprog 0x116f
```

Expected Output:

```text
main+0x5
```

Upcoming Topics:

- Address lookup
- Nearest-symbol search
- Offset computation
- Resolver engine

---

# Phase 2 Summary

## Features Added

- Address resolution
- Function ownership validation
- Offset calculation
- Invalid address detection

---

## Example Usage

Resolve address:

```bash
./build/symresolve ./build/testprog 0x115d
```

Output:

```text
bar+0x5
```

Resolve another address:

```bash
./build/symresolve ./build/testprog 0x116f
```

Output:

```text
main+0x5
```

Invalid address:

```bash
./build/symresolve ./build/testprog 0x2000
```

Output:

```text
Address not found
```

---

## Concepts Learned

```text
Address
    ↓
Owning Function
    ↓
Offset Calculation
    ↓
Symbol+Offset
```

---

## Next Phase

Phase 3 - Fast Symbol Lookup

Topics:

- Symbol sorting
- Binary search
- Lookup optimization

---

# Phase 3 Summary

## Features Added

- Symbol sorting
- Binary search lookup
- Symbol statistics

---

## Runtime Information

Listing symbols now displays:

```text
Symbols Loaded : 13
Lookup Method  : Binary Search
```

---

## Concepts Learned

### Symbol Indexing

Symbols are sorted by their starting address.

Example:

```text
0x1149 foo
0x1158 bar
0x116a main
```

---

### Binary Search

Instead of checking every symbol:

```text
Address
    ↓
Symbol 1
Symbol 2
Symbol 3
...
```

the resolver repeatedly halves the search space:

```text
Address
    ↓
Middle Symbol
    ↓
Upper Half / Lower Half
    ↓
Match
```

---

## Performance

Phase 2:

```text
O(N)
```

Phase 3:

```text
O(log N)
```

---

## Next Phase

Phase 4 - C++ Demangling

Topics:

- Name mangling
- C++ symbol encoding
- abi::__cxa_demangle()
- Human-readable symbol output

---

# Phase 4 Summary

## Features Added

- C++ demangling support
- Demangler module
- C++ runtime integration
- Human-readable function names

---

## Examples

### Free Function

Raw:

```text
_Z6squarei
```

Demangled:

```text
square(int)
```

---

### Class Method

Raw:

```text
_ZN4Math10Calculator3addEii
```

Demangled:

```text
Math::Calculator::add(int, int)
```

---

### Overloaded Function

Raw:

```text
_ZN4Math10Calculator3addEdd
```

Demangled:

```text
Math::Calculator::add(double, double)
```

---

## Concepts Learned

```text
C++ Source
      ↓
Compiler
      ↓
Mangled Symbol
      ↓
ELF Symbol Table
      ↓
Demangler
      ↓
Readable Symbol
```

---

## Why Mangling Exists

Supports:

- Function overloading
- Namespaces
- Classes
- Templates
- ABI compatibility

---

## Next Phase

Phase 5 - Source Location Resolution

Topics:

- DWARF debug information
- Source file mapping
- Line number mapping
- addr2line-style functionality

---

# Phase 5 Summary

## Features Added

- Source file lookup
- Line number lookup
- addr2line integration
- Source mapping support

---

## Example

Input:

```bash
./build/symresolve build/testcpp 0x257a
```

Output:

```text
Math::Calculator::add(int, int)+0x0

Source :
tests/testcpp.cpp:9
```

---

## Address Translation Pipeline

```text
Address
    ↓
Binary Search
    ↓
Symbol Resolution
    ↓
C++ Demangling
    ↓
Source Resolution
    ↓
File:Line
```

---

## Concepts Learned

### Source-Level Debugging

```text
Machine Address
       ↓
Function Name
       ↓
Source File
       ↓
Line Number
```

This is the mechanism used by:

- gdb
- addr2line
- perf
- backtrace()
- crash handlers

---

## Current Capabilities

SymResolve can now:

✅ Parse ELF symbols

✅ Resolve addresses to functions

✅ Demangle C++ symbols

✅ Resolve source file locations

✅ Resolve source line numbers

---

## Next Phase

Phase 6 - Shared Library Resolution

Topics:

- Dynamic linking
- Shared objects (.so)
- Imported symbols
- Runtime symbol ownership

---

# Phase 6 Summary

## Features Added

- Shared library discovery
- Runtime dependency reporting
- Dynamic linking visibility

---

## Example

Running:

```bash
./build/symresolve build/testcpp
```

now displays:

```text
Shared Libraries
-------------------------
linux-vdso.so.1
libstdc++.so.6
libgcc_s.so.1
libc.so.6
libm.so.6
/lib64/ld-linux-x86-64.so.2
```

---

## Dynamic Linking Model

```text
Executable
      ↓
Imported Symbols
      ↓
Dynamic Loader
      ↓
Shared Libraries
      ↓
Resolved Runtime Addresses
```

---

## Concepts Learned

### Imported Symbols

Examples:

```text
printf
memcpy
__libc_start_main
```

These are referenced by the executable but provided by shared libraries.

---

### Runtime Dependencies

Discovered using:

```bash
ldd
```

---

## Final SymResolve Capability Pipeline

```text
ELF File
      ↓
Symbol Extraction
      ↓
Address Resolution
      ↓
Binary Search Lookup
      ↓
C++ Demangling
      ↓
Source Resolution
      ↓
Shared Library Discovery
```

---

## Project Status

✅ SymResolve Complete

---

## Next Project

TraceBack

Goal:

```text
Stack Frame
      ↓
Return Address
      ↓
SymResolve
      ↓
Function + File + Line
```

to generate human-readable stack traces.