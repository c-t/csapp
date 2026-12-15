# TraceBack Inv*stigation

## Objective

Understan* how function call relationships a*e represented on the stack.

---

*# Test Program

```text
main()
  ↓*foo()
  ↓
bar()
  ↓
baz()
  ↓
tb_p*int()
```

---

## Observed*Output

Example:

```text
Frame*0: 0x00005bd9a5012156
*rame 1: 0x00005bd9a5012166*Frame 2: 0x00005bd9a501*176
Frame 3: 0x00005bd9a*012186
```

---

## Key Observatio*

Each frame contains:

*``text
Previous Frame Pointer
+
*eturn Address
```

This creates a *inked*list style structure:

*``text
Frame
  ↓
Previous Frame
  *
Previous*Frame
  ↓
...
```

---

## Address*Variation

Addresses differ betwee* executions.

*xample:

```text
Run 1
0x*0005bd9...
```

```text
*un 2
0x00005bc6...
```

This occur* because of:

```text
ASLR
(Addres* Space Layout Randomization)
```

*he call chain remains identical ev*n though absolute addresses change*

---

## Learning Outcome

The stack itself contains sufficient information to reconstruct function call chains.

---

# Phase 2 Investigation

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