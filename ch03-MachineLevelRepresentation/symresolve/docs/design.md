# SymResolve Design

## Overview

SymResolve is a CS:APP Chapter 3 project that explores ELF symbol tables and how tools such as gdb, addr2line, perf, and crash dump analyzers convert machine addresses into human-readable symbol names.

The project is implemented in multiple phases, beginning with symbol table exploration and gradually adding address resolution, demangling, source mapping, and shared-library support.

---

## Phase 1: Symbol Table Explorer

### Goal

Read an ELF executable and display all function symbols present in its symbol table.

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

## Architecture

```text
ELF Executable
      |
      v
ELF Header
      |
      v
Section Headers
      |
      +----> .symtab
      |
      +----> .strtab
                   |
                   v
             Symbol Extraction
                   |
                   v
              Symbol Database
                   |
                   v
             Symbol Printing
```

---

## Components

### main.c

Responsibilities:

- Argument validation
- Program flow control
- Symbol loading
- Symbol display

---

### elf_reader.c

Responsibilities:

- ELF file validation
- ELF header processing

---

### symbols.c

Responsibilities:

- Locate .symtab
- Locate .strtab
- Parse Elf64_Sym entries
- Filter function symbols
- Build in-memory symbol database
- Print symbol information

---

## ELF Structures Used

### Elf64_Ehdr

Used to:

- Verify ELF signature
- Locate section header table

### Elf64_Shdr

Used to:

- Traverse ELF sections
- Locate .symtab
- Locate .strtab

### Elf64_Sym

Used to represent individual symbols.

Important fields:

```c
st_name
st_value
st_size
st_info
```

---

## Internal Data Structure

```c
typedef struct
{
    char     name[MAX_SYMBOL_NAME];
    uint64_t address;
    uint64_t size;
    uint8_t  type;
} Symbol;
```

---

## Current Scope

Implemented:

- ELF validation
- Symbol table discovery
- String table discovery
- Function symbol extraction
- Symbol reporting

Not Yet Implemented:

- Address lookup
- Closest-symbol resolution
- Offset calculations
- C++ demangling
- DWARF source mapping
- Shared-library resolution

---

# Phase 2 - Address Resolution

## Goal

Translate an address into:

```text
Function + Offset
```

Example:

```text
0x115d
```

becomes:

```text
bar+0x5
```

---

## Resolution Flow

```text
Address
    ↓
Search Symbol Database
    ↓
Find Owning Function
    ↓
Calculate Offset
    ↓
Display Symbol+Offset
```

---

## Resolution Logic

A symbol owns an address when:

```c
address >= symbol.address
```

and

```c
address < symbol.address + symbol.size
```

---

## New API

```c
const Symbol *resolve_address(uint64_t address);
```

Returns:

- Matching symbol
-`NULL` if no symbol owns the address

---

# Phase 3 - Symbol Indexing and Fast Lookup

## Goal

Optimize address resolution by replacing linear search with binary search.

---

## Symbol Database

After symbol extraction, all symbols are sorted by address.

Example:

```text
0x1000 _init
0x1060 _start
0x1149 foo
0x1158 bar
0x116a main
```

---

## Sorting

Symbols are sorted using:

```c
qsort()
```

Comparator:

```c
compare_symbols()
```

Sort key:

```text
symbol.address
```

---

## Binary Search

Previous algorithm:

```text
Linear Search
Complexity: O(N)
```

Current algorithm:

```text
Binary Search
Complexity: O(log N)
```

---

## Resolution Flow

```text
Address
    ↓
Binary Search
    ↓
Matching Symbol
    ↓
Offset Calculation
    ↓
Symbol+Offset
```

---

## Additional API

```c
size_t symbol_count(void);
```

Provides runtime statistics for the symbol database.

---

# Phase 4 - C++ Symbol Demangling

## Goal

Convert mangled C++ symbols into human-readable names.

---

## Problem

ELF symbol tables contain compiler-generated names.

Example:

```text
_Z6squarei
```

This is difficult for humans to interpret.

---

## Solution

A dedicated demangling module was introduced.

```text
ELF Symbol
     ↓
Demangler
     ↓
Readable Symbol
```

Example:

```text
_Z6squarei
```

becomes:

```text
square(int)
```

---

## New Components

### demangle.h

Exports:

```c
const char *demangle_symbol(const char *name);
```

---

### demangle.cpp

Uses:

```cpp
abi::__cxa_demangle()
```
from:

```cpp
<cxxabi.h>
```

to convert mangled names into readable form.

---

## Updated Symbol Loading Flow

```text
Read ELF Symbol
        ↓
Extract Raw Name
        ↓
Demangle Name
        ↓
Store Readable Name
        ↓
Insert Into Symbol Database
```

---

## Supported Constructs

- Free functions
- Function overloading
- Class methods
- Namespaces
- STL symbols

---

# Phase 5 - Source Location Resolution

## Goal

Translate addresses into source code locations.

Example:

```text
0x257a
```

becomes:

```text
Math::Calculator::add(int, int)

tests/testcpp.cpp:9
```

---

## Design

Phase 5 introduces a source resolution layer.

Previous flow:

```text
Address
    ↓
Symbol Database
    ↓
Function Name
```

Current flow:

```text
Address
    ↓
Symbol Database
    ↓
Function Name
    ↓
Source Resolver
    ↓
File:Line
```

---

## Source Resolver

A dedicated module invokes:

```bash
addr2line
```

and retrieves:

```text
Source File
Line Number
```

for a given address.

---

## New Module

### source_info.c

Responsibilities:

- Build addr2line command
- Execute addr2line
- Parse results
- Display source location

---

### source_info.h

Exports:

```c
int print_source_location(
    const char *elf_file,
    unsigned long address);
```

---

## Benefits

This phase establishes the connection between:

```text
Executable Code
      ↓
Function Symbol
      ↓
Source Code
```

which is required by debuggers, profilers, and crash analyzers.

---

# Phase 6 - Shared Library Resolution

## Goal

Expose the shared libraries required by an executable.

---

## Problem

Imported symbols appear inside ELF symbol tables.

Examples:

```text
printf@GLIBC_2.2.5

memcpy@GLIBC_2.14

__libc_start_main@GLIBC_2.34
```

These symbols are referenced by the executable but implemented elsewhere.

---

## Design

Phase 6 introduces a shared-library discovery layer.

Previous flow:

```text
Address
      ↓
Symbol
      ↓
Source Location
```

Current flow:

```text
Address
      ↓
Symbol
      ↓
Source Location
      ↓
Owning Runtime Libraries
```

---

## Shared Library Resolver

A dedicated module executes:

```bash
ldd
```

and captures runtime dependencies.

---

## New Module

### shared_libs.c

Responsibilities:

- Execute ldd
- Retrieve dependency information
- Display runtime libraries

---

### shared_libs.h

Exports:

```c
void print_shared_libraries(
    const char *elf_file);
```

---

## Learning Outcome

Understand how dynamically linked symbols are discovered and resolved at runtime through shared libraries.