# minish

`minish` is a small interactive Unix command interpreter for exploring
process creation and control flow. It is the first Chapter 8 tool; job
control, tracing, and supervision remain separate tools in the chapter
sequence.

## Progress

- [x] Phase 0 - Investigation and design boundaries
- [x] Phase 1 - Input loop and command parsing
- [ ] Phase 2 - Foreground command execution
- [ ] Phase 3 - Built-ins and lifecycle errors
- [ ] Phase 4 - Interactive behavior and demonstration
- [ ] Phase 5 - Parser and process tests
- [ ] Phase 6 - minish v1.0

## Proposed scope

The initial shell will read one command per line, parse simple arguments,
run external programs in the foreground, and wait for them to finish.
`cd`, `exit`, and `help` will be built-ins. The parser will support quoted
arguments but will not expand variables, glob patterns, or command
substitutions.

Pipelines, redirection, background jobs, and job control are out of scope for
the initial release. The later `jobctl` tool will focus on job-control
behavior.

See the [investigation](docs/investigations.md), [design](docs/design.md),
and [phase notes](docs/notes.md).

## Phase 1: parse-only shell

Phase 1 reads one line at a time, tokenizes arguments, and displays the parsed
argument vector. It does not execute commands yet. Use a terminal for the
prompt and phase notice, or pipe lines in for non-interactive testing.

```bash
cd ch08-ExceptionalControlFlow/minish
make
make run
make test
```

Parsing splits on unquoted spaces and tabs, supports adjacent quoted and
unquoted text, preserves empty quoted arguments, and treats backslash as an
escape outside single quotes. Unmatched quotes and trailing escapes are
reported, and the input loop continues.
