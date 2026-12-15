# TraceBack Investigation

## Objective

Understand how function call relationships are represented on the stack.

---

## Test Program

```text
main()
  ↓
foo()
  ↓
bar()
  ↓
baz()
  ↓
tb_print()
```

---

## Observed Output

Example:

```text
Frame 0: 0x00005bd9a5012156
Frame 1: 0x00005bd9a5012166
Frame 2: 0x00005bd9a5012176
Frame 3: 0x00005bd9a5012186
```

---

## Key Observations

Each frame contains:

```text
Previous Frame Pointer
+
Return Address
```

This creates a linked-list style structure:

```text
Frame
  ↓
Previous Frame
  ↓
Previous Frame
  ↓
...
```

---

## Address Variation

Addresses differ between executions.

Example:

```text
Run 1
0x00005bd9...
```

```text
Run 2
0x00005bc6...
```

This occurs because of:

```text
ASLR
(Address Space Layout Randomization)
```

The call chain remains identical even though absolute addresses change.

---

## Learning Outcome

The stack itself contains sufficient information to reconstruct function call chains.

---

## Phase 2 Investigation

## Objective

Understand how return addresses can be translated into function names.

---

## Test Call Chain

```text
main()
  ↓
foo()
  ↓
bar()
  ↓
baz()
  ↓
tb_print()
```

---

## Observed Output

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

## Key Learning

Return addresses alone are not very useful.

Example:

```text
0x00005bd9a5012156
```

becomes significantly more meaningful when resolved to:

```text
baz
```

---

## Runtime Frames

Observed frames:

```text
__libc_start_main
_start
```

confirm the execution path:

```text
Kernel
   ↓
_start
   ↓
__libc_start_main
   ↓
main
```

This matches observations from the SymResolve project.

---

## Important Discovery

A stack trace contains enough information to reconstruct function call relationships at runtime.