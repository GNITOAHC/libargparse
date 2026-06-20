# libargparse

A small, portable **C99** command-line parsing library. It blends three proven
designs:

- **argparse** (Python) — declarative flags and positionals
- **Cobra** (Go) — a subcommand tree with per-command and persistent flags
- **getopt / POSIX** — familiar Unix parsing rules, **implemented from scratch**
  (the library does not use `<getopt.h>`)

It is a real multi-file library (static `libargparse.a` + a public header), not a
single-header drop-in.

## Design: bind-to-variable

Every flag and positional is declared with a pointer to one of _your_ variables.
Parsing writes the converted value straight into it. A variable's initial value
is its default, so unset flags keep what you gave them. No lookups, no result
objects.

```c
#include "argparse.h"

int main(int argc, char **argv) {
    bool verbose = false;
    const char *output = "a.out";
    const char *input = NULL;

    argparse_t *p = argparse_new("mytool", "A small example program.");
    argparse_command_t *root = argparse_root(p);

    argparse_flag_bool(root, 'v', "verbose", &verbose, "enable verbose output");
    argparse_flag_string(root, 'o', "output", &output, "output file");
    argparse_positional_required(
        argparse_positional_string(root, "input", &input, "input file"), true);

    if (argparse_parse(p, argc, argv) != ARGPARSE_OK) {
        argparse_free(p);
        return 1;
    }
    /* use verbose / output / input ... */
    argparse_free(p);
    return 0;
}
```

## Subcommands (Cobra-style)

Build a command tree and attach a handler to each leaf. `argparse_run` parses,
descends to the matched command, fills its variables, and calls its handler.

```c
argparse_command_t *commit = argparse_command_add(root, "commit", "Record changes");
argparse_flag_string(commit, 'm', "message", &message, "commit message");
argparse_command_set_handler(commit, commit_main);

return argparse_run(parser, argc, argv);   /* mytool commit -m "hi" */
```

Mark a flag **persistent** to make it inherited by every descendant command
(a "global" flag):

```c
argparse_flag_t *vf = argparse_flag_bool(root, 'v', "verbose", &verbose, "...");
argparse_flag_persistent(vf, true);
```

## Parsing rules

| Syntax           | Meaning                                    |
| ---------------- | ------------------------------------------ |
| `-v`             | boolean short flag                         |
| `-abc`           | cluster of short flags                     |
| `-o value`       | short flag with a separate value           |
| `-ovalue`        | short flag with an attached value          |
| `-o=value`       | short flag with an `=` value               |
| `--output value` | long flag with a separate value            |
| `--output=value` | long flag with an `=` value                |
| `--`             | stop option parsing; the rest are operands |
| `-`              | a lone dash is an operand (e.g. stdin)     |

Operands fill the current command's positionals in order. Any operand beyond the
declared positionals becomes _leftover_ (along with everything after it),
reachable from a handler via `ctx->argc` / `ctx->argv` — handy for passthrough,
e.g. both `mytool exec -- ls -la` and `mytool exec ls -la` work. A `--`
separator is no longer required to collect leftover args.

`-h` / `--help` is handled automatically (toggle with `argparse_set_auto_help`).
Parse errors are printed to stderr by default (toggle with
`argparse_set_print_errors`); the message is also available via
`argparse_error`.

## Building

```sh
make            # build libargparse.a
make shared     # build libargparse.so
make test       # build and run the test suite
make examples   # build examples into build/
make install    # install header + lib under $(PREFIX) (default /usr/local)
make clean
```

Link against it:

```sh
cc myprog.c -Ipath/to/libargparse/include path/to/libargparse/libargparse.a -o myprog
```

## Memory & lifetime

The parser owns the entire command tree; `argparse_free` tears it all down.
String arguments you pass (program name, flag/positional names, help text) are
**borrowed, not copied** — they must outlive the parser. String literals satisfy
this automatically.

## Project layout

```
include/argparse.h   public API (opaque types)
src/                  argparse, command, flag, positional, parse, convert, help, error
tests/                assertion-based unit tests
examples/             simple.c (flags + positionals), git_like.c (subcommand tree)
```

## Status

Implemented: short/long flags, `=`/attached/clustered forms, typed values
(bool/int/double/string), positionals, defaults, required, `--`, automatic help,
the subcommand tree, and persistent flags.

Deliberately deferred: repeated-count flags (`-vvv`), long-option prefix
abbreviation, choices/enums, mutually-exclusive groups, environment-variable
fallback, aliases, mistyped-command suggestions, and shell completion.
