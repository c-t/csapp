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