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

### Next phase

Implement the input loop and command parser, with tests for quoting and
malformed input.
