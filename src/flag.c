/* flag.c - optional argument registration, tuning, and lookup. */

#include <stdlib.h>
#include <string.h>

#include "internal.h"

/* Allocate a flag, bind it to the caller's variable, and attach it to `cmd`.
 * Returns NULL on bad arguments or allocation failure. */
static struct argparse_flag *flag_add(struct argparse_command *cmd, char sh,
                                      const char *lng, arg_type_t type,
                                      void *out, const char *help)
{
    struct argparse_flag *flag;

    if (cmd == NULL || out == NULL || (sh == 0 && lng == NULL)) {
        return NULL;
    }

    flag = calloc(1, sizeof(*flag));
    if (flag == NULL) {
        return NULL;
    }
    flag->short_name = sh;
    flag->long_name = lng;
    flag->type = type;
    flag->out = out;
    flag->help = help;

    if (!argparse_command_add_flag(cmd, flag)) {
        free(flag);
        return NULL;
    }
    return flag;
}

argparse_flag_t *argparse_flag_bool(argparse_command_t *cmd, char sh,
                                    const char *lng, bool *out,
                                    const char *help)
{
    return flag_add(cmd, sh, lng, ARG_BOOL, out, help);
}

argparse_flag_t *argparse_flag_int(argparse_command_t *cmd, char sh,
                                   const char *lng, int *out, const char *help)
{
    return flag_add(cmd, sh, lng, ARG_INT, out, help);
}

argparse_flag_t *argparse_flag_double(argparse_command_t *cmd, char sh,
                                      const char *lng, double *out,
                                      const char *help)
{
    return flag_add(cmd, sh, lng, ARG_DOUBLE, out, help);
}

argparse_flag_t *argparse_flag_string(argparse_command_t *cmd, char sh,
                                      const char *lng, const char **out,
                                      const char *help)
{
    return flag_add(cmd, sh, lng, ARG_STRING, out, help);
}

void argparse_flag_required(argparse_flag_t *flag, bool required)
{
    if (flag != NULL) {
        flag->required = required;
    }
}

void argparse_flag_persistent(argparse_flag_t *flag, bool persistent)
{
    if (flag != NULL) {
        flag->persistent = persistent;
    }
}

/* Search a single command's flag list by short letter. */
static struct argparse_flag *find_short_local(struct argparse_command *cmd,
                                              char short_name)
{
    size_t i;
    for (i = 0; i < cmd->n_flags; i++) {
        if (cmd->flags[i]->short_name == short_name) {
            return cmd->flags[i];
        }
    }
    return NULL;
}

/* Search a single command's flag list by long name. */
static struct argparse_flag *find_long_local(struct argparse_command *cmd,
                                             const char *long_name)
{
    size_t i;
    for (i = 0; i < cmd->n_flags; i++) {
        const char *name = cmd->flags[i]->long_name;
        if (name != NULL && strcmp(name, long_name) == 0) {
            return cmd->flags[i];
        }
    }
    return NULL;
}

/* Search a single command's flag list, matching exactly `len` bytes. */
static struct argparse_flag *find_long_local_n(struct argparse_command *cmd,
                                               const char *long_name, size_t len)
{
    size_t i;
    for (i = 0; i < cmd->n_flags; i++) {
        const char *name = cmd->flags[i]->long_name;
        if (name != NULL && strncmp(name, long_name, len) == 0 &&
            name[len] == '\0') {
            return cmd->flags[i];
        }
    }
    return NULL;
}

struct argparse_flag *argparse_flag_find_short(struct argparse_command *cmd,
                                               char short_name)
{
    struct argparse_command *node = cmd;
    if (short_name == 0) {
        return NULL;
    }
    /* The current command sees all its own flags; ancestors contribute only
     * their persistent flags. */
    for (; node != NULL; node = node->parent) {
        struct argparse_flag *flag = find_short_local(node, short_name);
        if (flag != NULL && (node == cmd || flag->persistent)) {
            return flag;
        }
    }
    return NULL;
}

struct argparse_flag *argparse_flag_find_long(struct argparse_command *cmd,
                                              const char *long_name)
{
    struct argparse_command *node = cmd;
    if (long_name == NULL) {
        return NULL;
    }
    for (; node != NULL; node = node->parent) {
        struct argparse_flag *flag = find_long_local(node, long_name);
        if (flag != NULL && (node == cmd || flag->persistent)) {
            return flag;
        }
    }
    return NULL;
}

struct argparse_flag *argparse_flag_find_long_n(struct argparse_command *cmd,
                                                const char *long_name,
                                                size_t len)
{
    struct argparse_command *node = cmd;
    if (long_name == NULL) {
        return NULL;
    }
    for (; node != NULL; node = node->parent) {
        struct argparse_flag *flag = find_long_local_n(node, long_name, len);
        if (flag != NULL && (node == cmd || flag->persistent)) {
            return flag;
        }
    }
    return NULL;
}
