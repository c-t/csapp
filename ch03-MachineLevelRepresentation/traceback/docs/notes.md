# TraceBack Notes

## Current Status

✅ Phase 1 Complete

---

## Features Implemented

### Frame Pointer Capture

Uses:

```c
__builtin_frame_address(0)
```

to obtain the current frame.

---

### Frame Traversal

Traverses:

```text
Current Frame
      ↓
Previous Frame
      ↓
Previous Frame
```

using frame pointers.

---

### Return Address Extraction

Each frame provides:

```text
Return Address
```

which identifies where execution will continue after a function returns.

---

## Build

```bash
make
```

---

## Run

```bash
./build/traceback
```

or

```bash
./build/testprog
```

---

## Example Output

```text
Frame 0: 0x...
Frame 1: 0x...
Frame 2: 0x...
Frame 3: 0x...
```

---

## Concepts Learned

- Stack frame layout
- Frame-pointer chains
- Return addresses
- Stack unwinding fundamentals

---

## Next Phase

Phase 2 - Symbolized Backtrace

Goal:

```text
Return Address
      ↓
Function Name
```

Expected Output:

```text
Frame 0: tb_print()
Frame 1: baz()
Frame 2: bar()
Frame 3: foo()
Frame 4: main()
```

---

## Phase 2 Summary

## Features Added

- Symbolized stack traces
- Function name resolution
- Runtime frame identification

---

## Example Output

```text
Frame 0: baz
Frame 1: bar
Frame 2: foo
Frame 3: main
Frame 4: 0x00007cab4662a601
Frame 5: __libc_start_main
Frame 6: _start
```

---

## Address Resolution Pipeline

```text
Stack Frame
      ↓
Return Address
      ↓
dladdr()
      ↓
Function Name
```

---

## Concepts Learned

### Symbolized Backtrace

Convert:

```text
0x55ab12345678
```

into:

```text
foo()
```

for easier debugging.

---

### Runtime Startup Sequence

Observed:

```text
_start
   ↓
__libc_start_main
   ↓
main
```

directly from the call stack.

---

## Next Phase

Phase 3 - Source Location Resolution

Goal:

```text
Frame
   ↓
Function
   ↓
File:Line
```

Example:

```text
Frame 1: foo
         testprog.c:20
```