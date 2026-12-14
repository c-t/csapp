# SymResolve Investigation

## ELF Symbol Sections

SymResolve relies on `.symtab` and `.strtab`. `.symtab` contains `Elf64_Sym`
entries, while `.strtab` contains the names referenced by `st_name`.

Important `Elf64_Sym` fields are:

- `st_name`: offset in `.strtab`.
- `st_value`: symbol address.
- `st_size`: symbol size.
- `st_info`: symbol type and binding.

Only entries with `ELF64_ST_TYPE(st_info) == STT_FUNC` are retained.

## Observed C Symbols

The C fixture contains application functions and ELF runtime functions:

```text
foo
bar
main
_start
deregister_tm_clones
register_tm_clones
__do_global_dtors_aux
frame_dummy
_fini
```

The startup sequence is:

```text
Kernel
  ↓
_start
  ↓
__libc_start_main
  ↓
main
```

Thus, `main` is the application entry point named by the source code, but the
ELF startup flow begins at `_start`.

## Imported Symbols

Symbols whose implementations are outside the executable may appear with zero
address and zero size. Examples include:

```text
printf@GLIBC_2.2.5
__libc_start_main@GLIBC_2.34
memcpy@GLIBC_2.14
```

These symbols are implemented in shared libraries. `ldd` exposes the runtime
dependency list, while the executable's `.symtab` provides the external names.

## Address Resolution

Resolution requires both the symbol address and size:

```text
offset = address - symbol.address
```

A C fixture run commonly produces:

```text
./build/symresolve ./build/testprog 0x115d
bar+0x5

./build/symresolve ./build/testprog 0x116f
main+0x5

./build/symresolve ./build/testprog 0x2000
Address not found
```

Address values can vary with compiler and linking configuration. PIE executables
use virtual addresses in the ELF symbol table and do not expose runtime base
address adjustment in this implementation.

## C++ Demangling

The C++ fixture uses function overloading and namespaced methods. Raw ELF names
include:

```text
_Z6squarei
_Z6squared
_ZN4Math10Calculator3addEii
_ZN4Math10Calculator3addEdd
_ZN4Math10Calculator3addEiii
```

SymResolve displays:

```text
square(int)
square(double)
Math::Calculator::add(int, int)
Math::Calculator::add(double, double)
Math::Calculator::add(int, int, int)
```

This is required because separate C++ overloads and namespaces can otherwise
produce linker symbol names that are difficult for users to interpret.

## Source Mapping

When built with debug information, `addr2line` can convert an address to a
source file and line:

```text
./build/symresolve ./build/testcpp 0x257a
Math::Calculator::add(int, int)+0x0
Source : tests/testcpp.cpp:9
```

The exact line number and address depend on the current fixture source and
compiler output.

## Shared Libraries

Running the C++ fixture reports dependencies such as:

```text
linux-vdso.so.1
libstdc++.so.6
libgcc_s.so.1
libc.so.6
libm.so.6
/lib64/ld-linux-x86-64.so.2
```

The exact paths and loader entries depend on the host system.
