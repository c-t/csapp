# StackViz design

StackViz inspects the active x86-64 stack frame from within the running
process. It is an educational runtime inspector, not a general-purpose
debugger or unwinder.

## Inspection flow

1. Capture the current stack and frame pointers.
2. Display the frame's saved frame pointer, return address, and frame size.
3. Dump nearby stack memory and render a frame-oriented view.
4. Follow frame links for a backtrace and recursion view.
5. Resolve available function symbols and source locations.

The frame-chain and local-variable demonstrations depend on compiler-generated
frame pointers. Build with debug information and `-fno-omit-frame-pointer`;
optimization may change or remove the source-level values being observed.

## Variable metadata

`stackviz_dump_vars` accepts caller-supplied variable descriptors containing a
name, frame-relative offset, size, and type label. This is an explicit
offset-based prototype: StackViz does not discover local variables or their
types from DWARF metadata.

## Boundaries

- x86-64 Linux runtime examples only
- No DWARF variable recovery
- No remote-process inspection or `ptrace`
- No guarantee of reliable frame walking for optimized or frame-pointer-
  omitted code