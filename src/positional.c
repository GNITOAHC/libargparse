/* positional.c - positional argument registration and tuning. */

#include <stdlib.h>

#include "internal.h"

/* Allocate a positional, bind it to the caller's variable, and attach it. */
static struct argparse_pos *pos_add(struct argparse_command *cmd,
                                    const char *name, arg_type_t type,
                                    void *out, const char *help)
{
    struct argparse_pos *pos;

    if (cmd == NULL || name == NULL || out == NULL) {
        return NULL;
    }

    pos = calloc(1, sizeof(*pos));
    if (pos == NULL) {
        return NULL;
    }
    pos->name = name;
    pos->type = type;
    pos->out = out;
    pos->help = help;

    if (!argparse_command_add_pos(cmd, pos)) {
        free(pos);
        return NULL;
    }
    return pos;
}

argparse_pos_t *argparse_positional_string(argparse_command_t *cmd,
                                           const char *name, const char **out,
                                           const char *help)
{
    return pos_add(cmd, name, ARG_STRING, out, help);
}

argparse_pos_t *argparse_positional_int(argparse_command_t *cmd,
                                        const char *name, int *out,
                                        const char *help)
{
    return pos_add(cmd, name, ARG_INT, out, help);
}

argparse_pos_t *argparse_positional_double(argparse_command_t *cmd,
                                           const char *name, double *out,
                                           const char *help)
{
    return pos_add(cmd, name, ARG_DOUBLE, out, help);
}

void argparse_positional_required(argparse_pos_t *pos, bool required)
{
    if (pos != NULL) {
        pos->required = required;
    }
}
