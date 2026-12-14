# SymResolve Investigation

## Objective

Understand how modern development tools map memory addresses to symbol names.

Examples:

- gdb
- addr2line
- perf
- backtrace()
- crash handlers

All rely on information contained within ELF symbol tables.

---

## ELF Sections Investigated

### .symtab

Stores symbol table entries.

Each entry is represented by an:

```c
Elf64_Sym
```

structure.

Important fields:

```c
st_name
st_value
st_size
st_info
```

---

### .strtab

Stores symbol names.

Example contents:

```text
main
foo
bar
printf
```

The symbol table stores offsets into .strtab rather than storing strings directly.

---

## Key Observations

Running SymResolve against the test executable produced more symbols than expected.

Example:

```text
deregister_tm_clones
register_tm_clones
__do_global_dtors_aux
frame_dummy
_start
foo
bar
main
```

Initially only:

```text
foo
bar
main
```

were expected.

---

## Explanation

The executable contains more than application code.

Final executable composition:

```text
Application Code
    +
Compiler Runtime
    +
CRT Startup Code
    +
glibc Support Code
```

As a result, additional functions appear in the symbol table.

---

## Startup Sequence Discovery

One important learning outcome was understanding that program execution does not begin at main().

Actual execution flow:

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

This is a fundamental concept in CS:APP Chapter 3.

---

## Imported Functions

Some symbols appeared with:

```text
Address = 0
Size = 0
```

Examples:

```text
printf@GLIBC_2.2.5
__libc_start_main@GLIBC_2.34
```

These are imported symbols.

The executable references them but does not contain their implementation.

Actual implementations reside in shared libraries such as:

```text
libc.so
```

Future phases will use this knowledge when implementing shared-library symbol resolution.

---

## Validation Performed

Reference tool:

```bash
nm build/testprog
```

Comparison performed against:

```bash
./build/symresolve build/testprog
```

Observed function addresses matched the ELF symbol table contents.

---

# Phase 2 Investigatio*

## Test Cases

### Exact Functio* Address

Input:

```text
0x1158
`*`

Output:

```text
bar+0x0
```

-*-

### Address Within Function

In*ut:

```text
0x115d
```

Output:

*``text
bar+0x5
```

---

### Addre*s Within Main

Input:

```text
0x1*6f
```

Output:

```text
main+0x5
*``

---

### Invalid Address

Inpu*:

```text
0x2000
```

Output:

``*text
Address not found
```

---

#* Key Learning

Address resolution *equires:

1. Identifying which fun*tion owns the address.
2. Computin* the offset from the start of the *unction.

Formula:

```text
offset*= address - function_start
```

Di*played as:

```text
function+offse*
```

---

# Phase 3 Investigation

## Objective

Improve symbol lookup performance without changing resolver functionality.

---

## Symbol Ordering

Observed symbol table after sorting:

```text
0x1000 _init
0x1060 _start
0x1090 deregister_tm_clones
0x10c0 register_tm_clones
0x1100 __do_global_dtors_aux
0x1140 frame_dummy
0x1149 foo
0x1158 bar
0x116a main
0x1198 _fini
```

Symbols are now ordered by address.

---

## Validation

### Exact Match

Input:

```bash
./build/symresolve ./build/testprog 0x1158
```

Output:

```text
bar+0x0
```

### Address Inside Function

Input:

```bash
./build/symresolve ./build/testprog 0x116f
```

Output:

```text
main+0x5
```

Results remain identical to Phase 2.

---

## Key Learning

Sorting enables logarithmic-time search.

Comparison:

```text
Linear Search  -> O(N)

Binary Search  -> O(log N)
```

This approach is commonly used in:

- Debuggers
- Profilers
- Symbol resolvers
- Crash analyzers

---

# Phase 4 Investigation*
## Objective

Understand why C++ *ymbols are mangled and how debugge*s recover human-readable names.

-*-

## Test Program

Added overload*d functions:

```cpp
square(int)

*quare(double)

Calculator::add(int*int)

Calculator::add(double,doubl*)

Calculator::add(int,int,int)
``*

---

## Raw ELF Symbols

Generat*d by the compiler:

```text
_Z6squ*rei
_Z6squared

_ZN4Math10Calculat*r3addEii
_ZN4Math10Calculator3addE*d
_ZN4Math10Calculator3addEiii
```*
---

## Demangled Output

Produce* by SymResolve:

```text
square(in*)

square(double)

Math::Calculato*::add(int, int)

Math::Calculator:*add(double, double)

Math::Calcula*or::add(int, int, int)
```

---

#* Key Learning

C++ function overlo*ding requires unique linker symbol*.

Without mangling:

```text
squa*e
square

add
add
add
```

would c*llide.

The compiler therefore enc*des type information into symbol n*mes.

---

## Additional Discovery*
Example:

```text
Math::Calculato*::name[abi:cxx11]() const
```

Thi* reveals ABI-specific information generated by modern GCC toolchains.

This demonstrates that symbol metadata contains significantly more information than simple function names.

---

# Phase 5 Investigation

## Objective

Understand how machine addresses map back to source code locations.

---

## Validation

### Address

```text
0x257a
```

Resolved to:

```text
Math::Calculator::add(int, int)
```

Source location:

```text
tests/testcpp.cpp:9
```

---

### Address

```text
0x2596
```

Resolved to:

```text
Math::Calculator::add(double, double)
```

Source location:

```text
tests/testcpp.cpp:14
```

---

### Address

```text
0x25b8
```

Resolved to:

```text
Math::Calculator::add(int, int, int)
```

Source location:

```text
tests/testcpp.cpp:19
```

---

## Key Learning

Debuggers do not directly understand source code.

The translation process is:

```text
Address
    ↓
Symbol Table
    ↓
DWARF Debug Information
    ↓
Source File
    ↓
Line Number
```

Phase 5 leverages:

```bash
addr2line
```

to perform this mapping.

---

## Important Observation

Addresses can now be correlated with:

- Function names
- Source files
- Exact source lines

This is the foundation for:

- Stack traces
- Crash analysis
- Performance profiling
- Source-level debugging