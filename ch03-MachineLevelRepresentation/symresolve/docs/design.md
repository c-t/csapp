# SymResolve Design

## Overview

SymResolve converts ELF symbol-table data into a small in-memory symbol database.
The CLI first loads the executable, optionally resolves an address, and reports
source information or shared libraries.

## Main Flow

```text
Command-line arguments
        ↓
load_symbols(path)
        ↓
Validate ELF header
        ↓
Locate .symtab and .strtab
        ↓
Extract STT_FUNC entries
        ↓
Demangle C++ names
        ↓
Sort by starting address
        ↓
List symbols or resolve address
```

## Components

### main.c

- Validates argument count.
- Loads symbols from the requested ELF file.
- Lists symbols and shared libraries when no address is provided.
- Resolves and formats addresses when an address is provided.
- Releases the in-memory symbol array.

### elf_reader.c

- Reads and validates the ELF header.
- Requires valid ELF magic and ELF64 class information.
- Supplies the low-level validation used before section parsing.

### symbols.c

- Opens the ELF file and reads section headers.
- Finds `.symtab` and `.strtab`.
- Reads `Elf64_Sym` entries.
- Filters entries whose type is `STT_FUNC`.
- Stores names, addresses, sizes, and types in `Symbol` records.
- Sorts records by address.
- Uses binary search for address resolution.

### demangle.cpp

- Wraps the Itanium C++ ABI demangler.
- Converts names such as `_Z6squarei` into `square(int)`.
- Returns the original name when demangling fails.

### source_info.c

- Builds an `addr2line -e <elf-file> <address>` command.
- Prints the first source location returned.
- Does not require a separate DWARF parser.

### shared_libs.c

- Builds an `ldd <elf-file>` command.
- Pipes the linker output to the CLI.
- Prints the heading and raw dependency lines.

## Symbol Model

```c
typedef struct
{
    char name[MAX_SYMBOL_NAME];
    uint64_t address;
    uint64_t size;
    uint8_t type;
} Symbol;
```

The array is sorted by `address`. Resolution considers an address only when:

```text
symbol.address <= address < symbol.address + symbol.size
```

Imported symbols have an address of zero and no source implementation in the
executable. They are reported in the symbol table but cannot be resolved to
that executable's source code.

## Address Resolution

Binary search examines candidate symbols using their sorted addresses:

```text
address < symbol.address
    search lower half

address >= symbol.address + symbol.size
    search upper half

otherwise
    matching symbol
```

The output format is:

```text
symbol_name+0xoffset
```

For example, address `0x116f` owned by `main` produces `main+0x5`.

## Testing

The test executable is built without linking `main.c`, so it can test the
library modules directly. It covers:

- C fixture symbol loading.
- C++ fixture symbol loading.
- Exact and in-function address resolution.
- Invalid addresses.
- C++ demangling.
- Missing ELF files.
