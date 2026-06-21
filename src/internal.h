// internal.h - private structures shared across libargparse source files.
//
// Nothing here is part of the public ABI. The full struct definitions live
// here so that the .c files can see each other's data, while include/argparse.h
// keeps these types opaque to library users.

#pragma once

#include <stddef.h>

#include "argparse.h"

// The value type a flag or positional carries.
typedef enum { ARG_BOOL, ARG_INT, ARG_DOUBLE, ARG_STRING } arg_type_t;

// A single optional argument (-v / --verbose, possibly with a value).
struct argparse_flag {
    char short_name;       // option letter, or 0 if none
    const char *long_name; // long name without dashes, or NULL if none
    arg_type_t type;       // value type
    void *out;             // points at the caller's bound variable
    const char *help;      // help text
    bool required;         // must appear
    bool persistent;       // inherited by descendant commands
    bool seen;             // set during parsing
};

// A single positional argument.
struct argparse_pos {
    const char *name; // display name
    arg_type_t type;  // value type
    void *out;        // points at the caller's bound variable
    const char *help; // help text
    bool required;    // must appear
    bool seen;        // set during parsing
};

// A node in the command tree. The root is created by argparse_new.
struct argparse_command {
    const char *name; // command token
    const char *help; // short description
    struct argparse_command *parent;

    struct argparse_command **children;
    size_t n_children, cap_children;

    const char **aliases; // borrowed alternate names matched during descent
    size_t n_aliases, cap_aliases;

    struct argparse_flag **flags;
    size_t n_flags, cap_flags;

    struct argparse_pos **positionals;
    size_t n_pos, cap_pos;

    argparse_handler_t handler;
    void *userdata; // per-command override for ctx->userdata, or NULL
};

// The parser owns the whole tree plus shared state.
struct argparse {
    struct argparse_command *root;
    char error[256];
    void *userdata;
    bool auto_help;
    bool print_errors;
};

// --- Shared internal helpers ---------------------------------------------

// command.c: allocate the root command for a new parser.
struct argparse_command *argparse_command_new_root(const char *name,
                                                   const char *help);

// command.c: recursively free a command and everything it owns.
void argparse_command_free(struct argparse_command *cmd);

// command.c: find a direct child command by name, or NULL.
struct argparse_command *
argparse_command_find_child(const struct argparse_command *cmd,
                            const char *name);

// command.c: append a flag/positional to a command's arrays. Returns false on
// OOM.
bool argparse_command_add_flag(struct argparse_command *cmd,
                               struct argparse_flag *flag);
bool argparse_command_add_pos(struct argparse_command *cmd,
                              struct argparse_pos *pos);

// flag.c: resolve a flag by short letter, searching `cmd` then walking up the
// parent chain for persistent flags. Returns NULL if not found.
struct argparse_flag *argparse_flag_find_short(struct argparse_command *cmd,
                                               char short_name);

// flag.c: resolve a flag by long name, with the same persistent inheritance.
struct argparse_flag *argparse_flag_find_long(struct argparse_command *cmd,
                                              const char *long_name);

// flag.c: like argparse_flag_find_long, but matches the first `len` bytes of
// `long_name` against the full registered name. This lets the parser look up a
// flag from a token slice without copying or truncating it.
struct argparse_flag *argparse_flag_find_long_n(struct argparse_command *cmd,
                                                const char *long_name,
                                                size_t len);

// convert.c: convert `text` into the slot pointed at by a flag/positional of
// the given type. Returns true on success, false on a conversion failure.
bool argparse_convert(arg_type_t type, const char *text, void *out);

// error.c: store a formatted error message on the parser. Always returns the
// supplied status for convenient `return argparse_fail(...)` use.
argparse_status_t argparse_fail(struct argparse *parser,
                                argparse_status_t status, const char *fmt, ...);

// parse.c: the shared engine used by both argparse_parse and argparse_run.
// On success, `*matched` is set to the deepest matched command and `*ctx` is
// populated with leftover args.
argparse_status_t argparse_parse_tree(struct argparse *parser, int argc,
                                      char **argv, bool descend,
                                      struct argparse_command **matched,
                                      argparse_context_t *ctx);
