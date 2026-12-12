# minish Development Notes

## Phase 0

Recorded the initial scope for `minish`: a small foreground-only command
interpreter that demonstrates parsing, `fork`, `execvp`, and `waitpid`.
Pipelines, redirection, expansions, background jobs, and job control are
excluded from the first release.

### Decisions and constraints

- `cd`, `exit`, and `help` are shell built-ins.
- External commands run in a child; the parent waits before reading the next
  command.
- Quoted arguments are in scope; full POSIX shell compatibility is not.
- The later `jobctl` tool owns job-control experiments.
- Implementation and build instructions begin in Phase 1.

## Phase 1

Implemented a line-oriented input loop and tokenizer.

### Parser behavior

- Splits on spaces and tabs outside quotes.
- Allows single- and double-quoted segments to be combined with unquoted text.
- Preserves empty quoted arguments.
- Treats backslash as escaping the next character outside single quotes.
- Reports unmatched quotes and trailing escapes, then continues with the next
  input line.
- Ignores empty lines and whitespace-only input.

### Validation

- Added unit tests for whitespace, token boundaries, quote concatenation,
  empty arguments, escapes, malformed input, null termination, and cleanup.
- Added parser error recovery to the CLI tests.

## Phase 2

Implemented foreground execution using `fork`, `execvp`, and `waitpid`. The
parent retries interrupted waits, reports normal exit and signal termination,
and returns to the input loop after child-level failures. The child reports
`execvp` errors and exits with status 127 for a missing command or 126 for
other execution failures. At EOF, the shell returns the last foreground
command's status, mapping signal termination to 128 plus the signal number.

### Validation

- Added executor tests for successful, nonzero, and signal-terminated
  commands.
- Added a CLI test proving a missing command and a nonzero exit do not prevent
  the next command from running.

## Phase 3

Implemented parent-process built-ins: `cd [directory]` (defaulting to
`$HOME`), `exit [status]` (0-255, defaulting to the last status), and `help`.
Invalid usage and `cd` errors report a nonzero command status but leave the
input loop active. Parser errors set status 2; EOF returns the latest command
status. `exit` frees parsed command storage before leaving the loop.

### Validation

- Added built-in dispatch and exit-status tests.
- Added CLI checks for parent-directory changes, `$HOME`, help output, failed
  `cd`, invalid `exit` arguments, and no processing after `exit`.

## Phase 4

Improved interactive use by showing the banner and prompt only when both
standard input and output are terminals, and printing a newline after
interactive EOF. Expanded `help` with parser rules, usage, and feature
boundaries. Added `make demo`, driven by `samples/demo.in`, to demonstrate
built-ins, child status reporting, and recovery after a failed command.

### Validation

- Added a demo smoke test for directory changes, child output, failure
  reporting, and continued execution.
- Verified the normal test and release targets still work.

## Phase 5

Expanded the focused suite with repeated successful/malformed parser cycles,
repeated alternating child exit statuses, and invalid built-in argument
checks. The CLI integration suite verifies prompt suppression for piped
input, malformed-input recovery, exit-status propagation, builtin effects,
and completion of the reproducible demo.

### Validation

- `make test` and `make release` pass with strict C11 warnings enabled.
- Parser, executor, and built-in tests also pass with AddressSanitizer and
  UndefinedBehaviorSanitizer.

## Phase 6

Integrated the v1.0 CLI and release surface. `--help` documents invocation,
`--version` reports the single `MINISH_VERSION` definition, and no options
starts the shell. Unknown options and extra arguments fail with usage
information. The release target verifies version/help output and invalid
invocations in addition to the complete functional suite.

### Validation

- `make release` passes the strict build, unit tests, CLI checks, and demo
  smoke test.

### Next phase

minish v1.0 is ready.
