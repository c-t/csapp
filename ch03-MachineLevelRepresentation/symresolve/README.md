# SymResolve

SymResolve is a CS:APP Chapter 3 project that explores how ELF executables map
machine addresses to function names and source locations.

## Features

- Validate ELF64 executables.
- Read `.symtab` and `.strtab`.
- Extract function symbols.
- Sort symbols by address and resolve addresses with binary search.
- Demangle C++ linker names with `abi::__cxa_demangle`.
- Map addresses to source files and line numbers with `addr2line`.
- Report shared-library dependencies with `ldd`.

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
│   ├── testcpp.cpp
│   └── test_symresolve.c
├── Makefile
└── README.md
```

## Building

Build the application:

```bash
make
```

Build the C fixture:

```bash
make testprog
```

Build the C++ fixture:

```bash
make testcpp
```

The C++ fixture can also be built directly:

```bash
g++ -g tests/testcpp.cpp -o build/testcpp
```

## Usage

List symbols and shared libraries:

```bash
./build/symresolve ./build/testprog
```

Resolve an address:

```bash
./build/symresolve ./build/testprog 0x116f
```

For C++ symbols:

```bash
./build/symresolve ./build/testcpp
./build/symresolve ./build/testcpp 0x257a
```

Example address resolution:

```text
main+0x5
Source : tests/testprog.c:13
```

Source output depends on the fixture being built with debug information and
the address being owned by a function in that executable.

## Testing

Build and run the test suite:

```bash
make test
```

The suite verifies:

- C and C++ ELF symbol loading.
- Address resolution and symbol offsets.
- C++ name demangling.
- Invalid-address handling.
- Missing ELF-file handling.

## Address Pipeline

```text
ELF Header
    ↓
Section Headers
    ↓
Symbol and String Tables
    ↓
Symbol Extraction
    ↓
Sorted Symbol Array
    ↓
Binary Search
    ↓
Function Name and Offset
    ↓
addr2line Source Location
```

## Shared Libraries

When invoked without an address, SymResolve also runs `ldd` for the ELF file
and prints the dynamic dependencies reported by the system linker.

This visibility is useful for understanding imported symbols, but shared
library addresses are not currently resolved by the address lookup mode.

## Related Documentation

- [Design](docs/design.md)
- [Investigation](docs/investigation.md)
- [Notes](docs/notes.md)
