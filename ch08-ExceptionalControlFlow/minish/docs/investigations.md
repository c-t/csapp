# minish Phase 0 Investigation

## Problem

A shell turns user-entered command lines into process actions. Even a small
shell must distinguish its own built-ins from external programs, create child
processes, handle `exec` failure, wait for child termination, and remain usable
after invalid input or a failed command.

## Learning goals

- Connect shell commands to `fork`, `exec`, and `waitpid`
- Understand why state-changing built-ins run in the shell process
- Separate parsing errors from process-creation and execution errors
- Observe child exit and signal status without implementing job control
- Test process behavior deterministically

## Scope decisions

The first release is a single-command, foreground-only shell. It supports
quoted arguments, `cd`, `exit`, and `help`, and uses `execvp` for external
commands. It does not attempt to be POSIX-shell compatible.

Pipelines, redirection, shell expansions, background jobs, and job control are
excluded. `jobctl` is the later tool for studying job control, avoiding a
large shell feature set in the first project.

## Process model

The parent reads and parses a line. Built-ins execute in the parent. For an
external command, the parent forks once; the child calls `execvp`, reports a
failed execution to standard error, and terminates with `_exit`. The parent
waits for that child, reports its result, and resumes the input loop.

## Correctness invariants

- Parser errors do not launch a child or terminate the shell.
- Built-ins that modify shell state execute in the parent process.
- A child that fails `execvp` never resumes the shell command loop.
- Every successfully created foreground child is waited for before the next
  prompt.
- EOF and `exit` terminate cleanly.
- System-call errors are reported; they are not converted into successful
  command results.

## Test strategy

- Test tokenization for whitespace, quoted words, escapes, empty input, and
  unmatched quotes.
- Test `cd`, `help`, and `exit` behavior without forking.
- Execute known-success and known-failure programs and inspect returned
  status.
- Execute a nonexistent program and verify the shell continues to process a
  following command.
- Use redirected input and output where possible; avoid scheduler-dependent
  assertions and terminal job-control assumptions.

## Phase 0 findings

- `minish` should demonstrate the ordinary foreground process lifecycle, not
  duplicate the later `jobctl` project.
- A parser with quoting is useful while variable expansion and other shell
  language features can remain out of scope.
- The shell loop, child error path, and parent-side built-ins form the
  foundation for subsequent phases.
