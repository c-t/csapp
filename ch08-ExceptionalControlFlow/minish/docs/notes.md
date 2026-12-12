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
- Added a CLI smoke test for parsed output and recovery after a quoting error.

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

### Next phase

Implement `cd`, `exit`, and `help` in the shell process, with lifecycle error
handling.
