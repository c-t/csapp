# CallScope implementation notes

- The examples target the System V AMD64 ABI on Linux and use debug-oriented
  compiler flags to make register and stack behavior easier to inspect.
- Argument placement depends on ABI classification; a source-level type alone
  does not imply that an argument is passed on the stack.
- The Windows x64 material is a conceptual comparison, not a Windows runtime
  test.
- `make test` currently runs only the pointer-argument example. The other
  files under `tests/` are not included in that Makefile target.

See [investigations](investigations.md) for phase-by-phase observations and
[abi_comparison](abi_comparison.md) for the ABI reference.