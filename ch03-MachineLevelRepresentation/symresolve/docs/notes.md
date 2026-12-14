# SymResolve Notes

## Core Concepts

### ELF Symbol Tables

An ELF executable stores function metadata in `.symtab`, while `.strtab`
contains the function names. Each symbol entry includes a name offset, address,
size, and type.

```text
Function Name
      ↓
Address
      ↓
Symbol Size
```

### Function Filtering

SymResolve reads only `STT_FUNC` entries. Object symbols and non-function
entries are not included in the symbol database.

### Address Resolution

Given an address, SymResolve finds the function that owns that address:

```text
offset = address - function_address
result = function_name + offset
```

Resolution returns no match when the address is outside every function range.

## Build Commands

```bash
make
make testprog
make testcpp
make test
```

The test target builds both fixtures and runs `build/test_symresolve`.

## C++ Demangling

Raw C++ linker names encode overload and namespace information. The demangler
restores names suitable for display:

```text
_Z6squarei
    ↓
square(int)

_ZN4Math10Calculator3addEii
    ↓
Math::Calculator::add(int, int)
```

## Source Locations

Source mapping depends on debug information:

```text
Machine Address
      ↓
addr2line
      ↓
Source File
      ↓
Line Number
```

Fixture source files are built with `-g`, so addresses in functions can be
associated with source locations.

## Shared Libraries

Shared-library information comes from `ldd`, not from the executable's local
symbol table. `ldd` reports the runtime dependencies and resolved library paths
for dynamically linked executables.

## Test Coverage

The test executable covers:

- C ELF fixture loading.
- C++ ELF fixture loading.
- Exact and in-function address resolution.
- Invalid address handling.
- C++ demangling.
- Missing ELF file handling.

Tests use the assert-based pattern used elsewhere in this repository.
