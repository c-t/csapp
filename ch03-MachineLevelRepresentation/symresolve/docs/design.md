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
const Symbol *resolve_address(uint64_t address);*```

Returns:

- Matching symbol
-*NULL if no symbol owns the address*