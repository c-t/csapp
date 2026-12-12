# minish

`minish` is a small interactive Unix command interpreter for exploring
process creation and control flow. It is the first Chapter 8 tool; job
control, tracing, and supervision remain separate tools in the chapter
sequence.

## Progress

- [x] Phase 0 - Investigation and design boundaries
- [x] Phase 1 - Input loop and command parsing
- [x] Phase 2 - Foreground command execution
- [x] Phase 3 - Built-ins and lifecycle errors
- [x] Phase 4 - Interactive behavior and demonstration
- [x] Phase 5 - Parser and process tests
- [x] Phase 6 - minish v1.0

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

## Phase 1: input and parsing

Phase 1 implemented the line reader and tokenizer. Parsing splits on unquoted
spaces and tabs, supports adjacent quoted and unquoted text, preserves empty
quoted arguments, and treats backslash as an escape outside single quotes.
Malformed quoting is reported without ending the input loop.

## Phase 2: foreground execution

Parsed commands now run as foreground child processes. `minish` uses
`fork`/`execvp`/`waitpid`, reports each child's exit status or terminating
signal, and continues after command-not-found and nonzero-exit results. On
EOF, its exit status is the last command's status.

## Phase 3: built-ins and lifecycle

The built-ins `cd`, `exit`, and `help` now run in the shell process.
`cd [directory]` changes the shell's working directory; bare `cd` uses
`$HOME`. `exit [status]` accepts decimal digits from 0 through 255 and
defaults to the most recent command status. Invalid arguments are reported
without terminating the shell. The interactive banner points users to
`help`; Ctrl-D also exits.

## Phase 4: interactive use and demo

The prompt and startup message appear only when both input and output are
terminals. EOF at an interactive prompt moves to a fresh line before the
shell exits. `help` documents command syntax, quoting, built-ins, and
unsupported shell features.

From the minish directory, run the deterministic example session with:

```bash
make demo
```

The input is in [samples/demo.in](samples/demo.in). It demonstrates built-in
help and directory changes, child execution and status reporting, and
continued operation after a nonzero child exit.

```bash
cd ch08-ExceptionalControlFlow/minish
make demo
```

The regular build and test commands are:

```bash
cd ch08-ExceptionalControlFlow/minish
make
make run
make test
```

`make test` covers parsing and cleanup, built-in validation, repeated
foreground child execution, child exit/signal status, error recovery, and the
demonstration input.

## minish v1.0

With no options, `build/minish` reads commands from standard input. The
command-line options are:

```text
minish --help
minish --version
```

Unknown options and extra arguments are rejected with a usage message. Build
and verify the release with:

```bash
cd ch08-ExceptionalControlFlow/minish
make release
```
