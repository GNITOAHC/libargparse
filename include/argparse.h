// argparse.h - public interface for libargparse
//
// A small, portable C99 command-line parsing library combining:
//   - an argparse-style declarative flag/positional API
//   - a Cobra-style subcommand tree
//   - getopt/POSIX-compatible parsing rules (implemented from scratch)
//
// Design model: bind-to-variable. Each flag/positional is declared with a
// pointer to a caller-owned variable; parsing writes the converted value
// directly into that variable. The variable's initial value acts as the
// default, so unset flags keep whatever you initialized them to.
//
// String arguments passed to this library (program name, flag names, help
// text) are borrowed, not copied. They must outlive the parser. String
// literals satisfy this automatically.

#pragma once

#include <stdbool.h>
#include <stdio.h>

// Library version (semver). Bump these in the release commit; the release
// workflow refuses to publish a tag vX.Y.Z that does not match them.
#define ARGPARSE_VERSION_MAJOR 0
#define ARGPARSE_VERSION_MINOR 1
#define ARGPARSE_VERSION_PATCH 0

// Single integer for compile-time checks, e.g.
//   #if ARGPARSE_VERSION_NUM >= ARGPARSE_VERSION_ENCODE(0, 2, 0)
#define ARGPARSE_VERSION_ENCODE(major, minor, patch)                           \
    ((major) * 10000 + (minor) * 100 + (patch))
#define ARGPARSE_VERSION_NUM                                                   \
    ARGPARSE_VERSION_ENCODE(ARGPARSE_VERSION_MAJOR, ARGPARSE_VERSION_MINOR,    \
                            ARGPARSE_VERSION_PATCH)

// Version string, e.g. "0.1.0". Two-level expansion so the macro values,
// not their names, are stringified.
#define ARGPARSE_STRINGIFY_(x) #x
#define ARGPARSE_STRINGIFY(x) ARGPARSE_STRINGIFY_(x)
#define ARGPARSE_VERSION                                                       \
    ARGPARSE_STRINGIFY(ARGPARSE_VERSION_MAJOR)                                 \
    "." ARGPARSE_STRINGIFY(ARGPARSE_VERSION_MINOR) "." ARGPARSE_STRINGIFY(     \
        ARGPARSE_VERSION_PATCH)

#ifdef __cplusplus
extern "C" {
#endif

// Opaque handle types. Their layout is private to the library.
typedef struct argparse argparse_t;                 // parser, owns root command
typedef struct argparse_command argparse_command_t; // a command tree node
typedef struct argparse_flag argparse_flag_t;       // handle to tune a flag
typedef struct argparse_pos argparse_pos_t; // handle to tune a positional

// Status / return codes. ARGPARSE_OK is 0; every error is non-zero.
typedef enum {
    ARGPARSE_OK = 0,
    ARGPARSE_HELP_REQUESTED,    // -h/--help was handled; caller should exit(0)
    ARGPARSE_ERR_UNKNOWN_FLAG,  // an unrecognized -x / --xyz was given
    ARGPARSE_ERR_MISSING_VALUE, // a value-taking flag had no value
    ARGPARSE_ERR_INVALID_VALUE, // a value failed type conversion
    ARGPARSE_ERR_MISSING_REQUIRED, // a required flag/positional was absent
    ARGPARSE_ERR_UNKNOWN_COMMAND,  // a subcommand token matched no child
    ARGPARSE_ERR_TOO_MANY_ARGS,    // more positionals than declared
    ARGPARSE_ERR_NOMEM             // out of memory during setup
} argparse_status_t;

// Context handed to a command handler. Fields are public for convenience.
typedef struct argparse_context {
    argparse_command_t *command; // the matched (leaf) command
    int argc;                    // count of leftover args (after `--` / extras)
    char **argv;                 // the leftover args themselves
    void *userdata; // per-command userdata if set, else the parser-global one
} argparse_context_t;

// A command handler. Return value becomes the result of argparse_run.
typedef int (*argparse_handler_t)(argparse_context_t *ctx);

// --- Lifecycle ------------------------------------------------------------

// Create a parser whose root command is named `prog`. Returns NULL on OOM.
argparse_t *argparse_new(const char *prog, const char *description);

// Free the parser and the entire command tree it owns. Safe on NULL.
void argparse_free(argparse_t *parser);

// The root command, on which top-level flags/positionals are declared.
argparse_command_t *argparse_root(argparse_t *parser);

// Attach an opaque pointer surfaced to handlers via ctx->userdata.
void argparse_set_userdata(argparse_t *parser, void *userdata);

// The most recent error message, or "" if none. Owned by the parser.
const char *argparse_error(argparse_t *parser);

// Toggle automatic -h/--help handling (default: on).
void argparse_set_auto_help(argparse_t *parser, bool enabled);

// Toggle automatic printing of errors to stderr on parse failure (default: on).
void argparse_set_print_errors(argparse_t *parser, bool enabled);

// --- Commands (subcommand tree) ------------------------------------------

// Add a child command under `parent`. Returns NULL on OOM.
argparse_command_t *argparse_command_add(argparse_command_t *parent,
                                         const char *name, const char *help);

// Set the function invoked for `cmd` when it is the matched command.
void argparse_command_set_handler(argparse_command_t *cmd,
                                  argparse_handler_t handler);

// Register an alternate name for `cmd`, matched during command descent exactly
// like the command's name. Aliases are borrowed, not copied, and must outlive
// the parser. Returns false on allocation failure.
bool argparse_command_add_alias(argparse_command_t *cmd, const char *alias);

// Attach an opaque pointer to `cmd`. When `cmd` (or one of its descendants that
// sets none of its own) is the matched command, this value is surfaced to the
// handler via ctx->userdata, taking precedence over argparse_set_userdata.
void argparse_command_set_userdata(argparse_command_t *cmd, void *userdata);

// --- Flags (bind-to-variable) --------------------------------------------
//
// `sh` is the short option letter (0 for none). `lng` is the long option name
// without dashes (NULL for none). `out` points to the caller's variable, whose
// initial value is used as the default. Returns a handle for argparse_flag_*
// tuners, or NULL on OOM.

argparse_flag_t *argparse_flag_bool(argparse_command_t *cmd, char sh,
                                    const char *lng, bool *out,
                                    const char *help);
argparse_flag_t *argparse_flag_int(argparse_command_t *cmd, char sh,
                                   const char *lng, int *out, const char *help);
argparse_flag_t *argparse_flag_double(argparse_command_t *cmd, char sh,
                                      const char *lng, double *out,
                                      const char *help);
argparse_flag_t *argparse_flag_string(argparse_command_t *cmd, char sh,
                                      const char *lng, const char **out,
                                      const char *help);

// Mark a flag as required (parse fails if absent).
void argparse_flag_required(argparse_flag_t *flag, bool required);

// Mark a flag as persistent: it is inherited by all descendant commands.
void argparse_flag_persistent(argparse_flag_t *flag, bool persistent);

// --- Positionals ----------------------------------------------------------
//
// Positionals are consumed in declaration order. `out` points to a caller
// variable used both for the default and the parsed result.

argparse_pos_t *argparse_positional_string(argparse_command_t *cmd,
                                           const char *name, const char **out,
                                           const char *help);
argparse_pos_t *argparse_positional_int(argparse_command_t *cmd,
                                        const char *name, int *out,
                                        const char *help);
argparse_pos_t *argparse_positional_double(argparse_command_t *cmd,
                                           const char *name, double *out,
                                           const char *help);

// Mark a positional as required (parse fails if absent).
void argparse_positional_required(argparse_pos_t *pos, bool required);

// --- Parse / run ----------------------------------------------------------

// Parse argv against the root command only (no subcommand descent). Fills the
// bound variables. `argv[0]` is treated as the program name and skipped.
argparse_status_t argparse_parse(argparse_t *parser, int argc, char **argv);

// Parse argv, descend the command tree to the matched command, fill bound
// variables, then invoke that command's handler. Returns the handler's value
// on success, or a negative-mapped status on parse failure. If --help was
// requested, prints help and returns 0.
int argparse_run(argparse_t *parser, int argc, char **argv);

// --- Help -----------------------------------------------------------------

// Print a one-line usage synopsis for `cmd` to `out`.
void argparse_print_usage(argparse_command_t *cmd, FILE *out);

// Print full help (usage, description, flags, positionals, subcommands).
void argparse_print_help(argparse_command_t *cmd, FILE *out);

#ifdef __cplusplus
}
#endif
