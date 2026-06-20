/* parse.c - the argv-scanning engine shared by argparse_parse and argparse_run.
 *
 * Supported syntax (no <getopt.h> is used):
 *   -v                boolean short flag
 *   -abc              cluster of short flags
 *   -o value          short flag with a separate value
 *   -ovalue           short flag with an attached value
 *   -o=value          short flag with an = value
 *   --output value    long flag with a separate value
 *   --output=value    long flag with an = value
 *   --                stops option parsing; the rest are operands
 *   -                 a lone dash is treated as an operand (e.g. stdin)
 *
 * Operands fill the current command's positionals in declaration order.
 * Operands after `--` that exceed the declared positionals become "leftover"
 * exposed through the handler context. Operands before `--` that exceed the
 * positionals are an error.
 */

#include <string.h>

#include "internal.h"

/* Recursively clear the per-parse "seen" markers so a parser can be reused. */
static void reset_seen(struct argparse_command *cmd)
{
    size_t i;
    for (i = 0; i < cmd->n_flags; i++) {
        cmd->flags[i]->seen = false;
    }
    for (i = 0; i < cmd->n_pos; i++) {
        cmd->positionals[i]->seen = false;
    }
    for (i = 0; i < cmd->n_children; i++) {
        reset_seen(cmd->children[i]);
    }
}

/* Store a value into a flag/positional, failing with a typed error. */
static argparse_status_t assign_value(struct argparse *p, arg_type_t type,
                                      void *out, const char *value,
                                      const char *what)
{
    if (!argparse_convert(type, value, out)) {
        return argparse_fail(p, ARGPARSE_ERR_INVALID_VALUE,
                             "invalid value '%s' for %s", value, what);
    }
    return ARGPARSE_OK;
}

/* Handle a "--name" / "--name=value" token. Advances *i past what it uses. */
static argparse_status_t handle_long(struct argparse *p,
                                     struct argparse_command *cmd, int argc,
                                     char **argv, int *i)
{
    char *tok = argv[*i];
    const char *body = tok + 2; /* skip the leading "--" */
    const char *eq = strchr(body, '=');
    /* The name is the slice of `body` before any '='. We never copy it, so a
     * long name cannot be silently truncated into a match for a shorter one. */
    const char *name = body;
    size_t name_len = eq != NULL ? (size_t)(eq - body) : strlen(body);
    const char *inline_value = eq != NULL ? eq + 1 : NULL;
    struct argparse_flag *flag;

    if (p->auto_help && name_len == 4 && memcmp(name, "help", 4) == 0 &&
        argparse_flag_find_long(cmd, "help") == NULL) {
        argparse_print_help(cmd, stdout);
        return ARGPARSE_HELP_REQUESTED;
    }

    flag = argparse_flag_find_long_n(cmd, name, name_len);
    if (flag == NULL) {
        return argparse_fail(p, ARGPARSE_ERR_UNKNOWN_FLAG,
                             "unknown flag '--%.*s'", (int)name_len, name);
    }

    if (flag->type == ARG_BOOL) {
        if (inline_value != NULL) {
            argparse_status_t s = assign_value(p, ARG_BOOL, flag->out,
                                               inline_value, flag->long_name);
            if (s != ARGPARSE_OK) {
                return s;
            }
        } else {
            *(bool *)flag->out = true;
        }
        flag->seen = true;
        (*i)++;
        return ARGPARSE_OK;
    }

    /* Value-taking long flag. */
    if (inline_value == NULL) {
        if (*i + 1 >= argc) {
            return argparse_fail(p, ARGPARSE_ERR_MISSING_VALUE,
                                 "flag '--%s' requires a value",
                                 flag->long_name);
        }
        inline_value = argv[*i + 1];
        (*i)++;
    }
    {
        argparse_status_t s = assign_value(p, flag->type, flag->out,
                                           inline_value, flag->long_name);
        if (s != ARGPARSE_OK) {
            return s;
        }
    }
    flag->seen = true;
    (*i)++;
    return ARGPARSE_OK;
}

/* Handle a "-abc" / "-o value" / "-ovalue" / "-o=value" token. */
static argparse_status_t handle_short(struct argparse *p,
                                      struct argparse_command *cmd, int argc,
                                      char **argv, int *i)
{
    char *tok = argv[*i];
    int j = 1; /* skip the leading '-' */

    while (tok[j] != '\0') {
        char c = tok[j];
        struct argparse_flag *flag;

        if (p->auto_help && c == 'h' &&
            argparse_flag_find_short(cmd, 'h') == NULL) {
            argparse_print_help(cmd, stdout);
            return ARGPARSE_HELP_REQUESTED;
        }

        flag = argparse_flag_find_short(cmd, c);
        if (flag == NULL) {
            return argparse_fail(p, ARGPARSE_ERR_UNKNOWN_FLAG,
                                 "unknown flag '-%c'", c);
        }

        if (flag->type == ARG_BOOL) {
            *(bool *)flag->out = true;
            flag->seen = true;
            j++;
            continue;
        }

        /* Value-taking short flag: the value is the rest of the token, the
         * part after '=', or the next argv element. */
        {
            const char *value;
            argparse_status_t s;
            char label[2];

            if (tok[j + 1] == '=') {
                value = &tok[j + 2];
            } else if (tok[j + 1] != '\0') {
                value = &tok[j + 1];
            } else {
                if (*i + 1 >= argc) {
                    return argparse_fail(p, ARGPARSE_ERR_MISSING_VALUE,
                                         "flag '-%c' requires a value", c);
                }
                value = argv[*i + 1];
                (*i)++;
            }

            label[0] = c;
            label[1] = '\0';
            s = assign_value(p, flag->type, flag->out, value, label);
            if (s != ARGPARSE_OK) {
                return s;
            }
            flag->seen = true;
            (*i)++;
            return ARGPARSE_OK; /* the value consumed the remainder */
        }
    }

    (*i)++;
    return ARGPARSE_OK;
}

/* Verify required flags (own + inherited persistent) and required positionals.
 */
static argparse_status_t check_required(struct argparse *p,
                                        struct argparse_command *matched)
{
    struct argparse_command *node;
    size_t i;

    for (node = matched; node != NULL; node = node->parent) {
        for (i = 0; i < node->n_flags; i++) {
            struct argparse_flag *f = node->flags[i];
            if (!f->required || f->seen) {
                continue;
            }
            if (node == matched || f->persistent) {
                if (f->long_name != NULL) {
                    return argparse_fail(p, ARGPARSE_ERR_MISSING_REQUIRED,
                                         "missing required flag '--%s'",
                                         f->long_name);
                }
                return argparse_fail(p, ARGPARSE_ERR_MISSING_REQUIRED,
                                     "missing required flag '-%c'",
                                     f->short_name);
            }
        }
    }

    for (i = 0; i < matched->n_pos; i++) {
        struct argparse_pos *pos = matched->positionals[i];
        if (pos->required && !pos->seen) {
            return argparse_fail(p, ARGPARSE_ERR_MISSING_REQUIRED,
                                 "missing required argument '%s'", pos->name);
        }
    }
    return ARGPARSE_OK;
}

argparse_status_t argparse_parse_tree(struct argparse *parser, int argc,
                                      char **argv, bool descend,
                                      struct argparse_command **matched,
                                      argparse_context_t *ctx)
{
    struct argparse_command *cmd = parser->root;
    size_t pos_index = 0;
    bool opts_ended = false;
    int i = 1; /* argv[0] is the program name */

    parser->error[0] = '\0';
    reset_seen(parser->root);

    ctx->command = cmd;
    ctx->argc = 0;
    ctx->argv = argv + argc; /* empty leftover by default */
    ctx->userdata = parser->userdata;
    *matched = cmd;

    while (i < argc) {
        char *tok = argv[i];

        if (!opts_ended && tok[0] == '-' && tok[1] == '-' && tok[2] == '\0') {
            opts_ended = true;
            i++;
            continue;
        }

        if (!opts_ended && tok[0] == '-' && tok[1] == '-') {
            argparse_status_t s = handle_long(parser, cmd, argc, argv, &i);
            if (s != ARGPARSE_OK) {
                return s;
            }
            continue;
        }

        if (!opts_ended && tok[0] == '-' && tok[1] != '\0') {
            argparse_status_t s = handle_short(parser, cmd, argc, argv, &i);
            if (s != ARGPARSE_OK) {
                return s;
            }
            continue;
        }

        /* Operand: subcommand token or positional. */
        if (descend && !opts_ended && pos_index == 0 && cmd->n_children > 0) {
            struct argparse_command *child =
                argparse_command_find_child(cmd, tok);
            if (child != NULL) {
                cmd = child;
                *matched = child;
                ctx->command = child;
                i++;
                continue;
            }
            if (cmd->n_pos == 0) {
                return argparse_fail(parser, ARGPARSE_ERR_UNKNOWN_COMMAND,
                                     "unknown command '%s'", tok);
            }
        }

        if (pos_index < cmd->n_pos) {
            struct argparse_pos *pos = cmd->positionals[pos_index];
            argparse_status_t s =
                assign_value(parser, pos->type, pos->out, tok, pos->name);
            if (s != ARGPARSE_OK) {
                return s;
            }
            pos->seen = true;
            pos_index++;
            i++;
            continue;
        }

        /* No positional slot left for this operand. */
        if (opts_ended) {
            ctx->argv = &argv[i];
            ctx->argc = argc - i;
            break;
        }
        return argparse_fail(parser, ARGPARSE_ERR_TOO_MANY_ARGS,
                             "unexpected argument '%s'", tok);
    }

    return check_required(parser, cmd);
}
