# minish Design

## Objective

Build a small interactive shell that makes the normal foreground process
lifecycle visible: read a command, create a child, replace the child image,
wait for it, and report its result.

## Proposed command behavior

- Read one command line at a time from standard input.
- Split arguments on unquoted spaces and tabs.
- Support single- and double-quoted arguments and backslash escapes outside
  single quotes.
- Ignore empty lines and report malformed quoting without terminating the
  shell.
- Dispatch `cd`, `exit`, and `help` in the shell process.
- Let `cd` accept an optional directory (defaulting to `HOME`) and `exit`
  accept an optional status from 0 through 255 (defaulting to the last status).
- Run other commands with `fork`, `execvp`, and `waitpid`.
- Return to the prompt after a foreground command exits or fails.
- Treat EOF as a normal request to exit.

`cd` must run in the shell process so its directory change persists.
Execution and parsing errors are reported explicitly. A failed `execvp` in a
child must not fall through into the shell loop.

## Boundaries

The initial release is foreground-only and accepts one command per line. It
does not implement pipes, redirection, environment expansion, globbing,
command substitution, background jobs, or job control. These boundaries keep
the first shell focused on process creation and waiting; `jobctl` is planned
for job-control behavior.

## Planned phases

1. **Phase 0 - Investigation**: record shell scope, process model, and tests.
   Complete.
2. **Phase 1 - Input and parsing**: implement the input loop, tokenization,
   quoted arguments, and parser errors. Complete.
3. **Phase 2 - Foreground execution**: implement `fork`/`execvp`/`waitpid`,
   status reporting, and command-not-found handling. Complete. The shell
   returns the last foreground command's exit status at EOF.
4. **Phase 3 - Built-ins and lifecycle**: implement `cd`, `exit`, `help`,
   EOF handling, and cleanup/error paths. Complete.
5. **Phase 4 - Interactive behavior**: add a clear prompt, usage guidance,
   and a small reproducible demonstration. Complete.
6. **Phase 5 - Tests**: cover parsing, built-ins, successful and failed
   commands, child status, and repeated command execution. Complete.
7. **Phase 6 - minish v1.0**: integrate documentation, tests, CLI behavior,
   and release checks. Complete.

## Validation strategy

Parser tests will verify token boundaries and malformed input. Process tests
will use deterministic commands such as `/bin/true` and `/bin/false`, plus a
nonexistent command, and will check that the shell remains usable after a
child exits or execution fails. Interactive tests will cover built-ins and
EOF without depending on timing or terminal-specific job-control behavior.
