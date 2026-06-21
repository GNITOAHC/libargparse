/* command.c - command tree construction, lookup, and teardown. */

#include <stdlib.h>
#include <string.h>

#include "internal.h"

/* Append `item` to a generic growable pointer array, doubling capacity as
 * needed. Returns true on success, false on allocation failure. */
static bool append_ptr(void ***items, size_t *count, size_t *cap, void *item)
{
    if (*count == *cap) {
        size_t new_cap = (*cap == 0) ? 4 : (*cap * 2);
        void **grown = realloc(*items, new_cap * sizeof(*grown));
        if (grown == NULL) {
            return false;
        }
        *items = grown;
        *cap = new_cap;
    }
    (*items)[(*count)++] = item;
    return true;
}

/* Allocate a zeroed command node with the given name and help text. */
static struct argparse_command *command_new(const char *name, const char *help,
                                            struct argparse_command *parent)
{
    struct argparse_command *cmd = calloc(1, sizeof(*cmd));
    if (cmd == NULL) {
        return NULL;
    }
    cmd->name = name;
    cmd->help = help;
    cmd->parent = parent;
    return cmd;
}

/* Shared with internal.h; used by argparse_new to build the root. */
struct argparse_command *argparse_command_new_root(const char *name,
                                                   const char *help)
{
    return command_new(name, help, NULL);
}

argparse_command_t *argparse_command_add(argparse_command_t *parent,
                                         const char *name, const char *help)
{
    struct argparse_command *child;

    if (parent == NULL || name == NULL) {
        return NULL;
    }

    child = command_new(name, help, parent);
    if (child == NULL) {
        return NULL;
    }

    if (!append_ptr((void ***)&parent->children, &parent->n_children,
                    &parent->cap_children, child)) {
        free(child);
        return NULL;
    }
    return child;
}

void argparse_command_set_handler(argparse_command_t *cmd,
                                  argparse_handler_t handler)
{
    if (cmd != NULL) {
        cmd->handler = handler;
    }
}

void argparse_command_set_userdata(argparse_command_t *cmd, void *userdata)
{
    if (cmd != NULL) {
        cmd->userdata = userdata;
    }
}

bool argparse_command_add_alias(argparse_command_t *cmd, const char *alias)
{
    if (cmd == NULL || alias == NULL) {
        return false;
    }
    return append_ptr((void ***)&cmd->aliases, &cmd->n_aliases,
                      &cmd->cap_aliases, (void *)alias);
}

struct argparse_command *
argparse_command_find_child(const struct argparse_command *cmd,
                            const char *name)
{
    size_t i;
    if (cmd == NULL || name == NULL) {
        return NULL;
    }
    for (i = 0; i < cmd->n_children; i++) {
        struct argparse_command *child = cmd->children[i];
        size_t a;
        if (strcmp(child->name, name) == 0) {
            return child;
        }
        for (a = 0; a < child->n_aliases; a++) {
            if (strcmp(child->aliases[a], name) == 0) {
                return child;
            }
        }
    }
    return NULL;
}

void argparse_command_free(struct argparse_command *cmd)
{
    size_t i;
    if (cmd == NULL) {
        return;
    }
    for (i = 0; i < cmd->n_children; i++) {
        argparse_command_free(cmd->children[i]);
    }
    for (i = 0; i < cmd->n_flags; i++) {
        free(cmd->flags[i]);
    }
    for (i = 0; i < cmd->n_pos; i++) {
        free(cmd->positionals[i]);
    }
    free(cmd->children);
    free(cmd->aliases);
    free(cmd->flags);
    free(cmd->positionals);
    free(cmd);
}

/* Internal append helpers exposed to flag.c / positional.c. */
bool argparse_command_add_flag(struct argparse_command *cmd,
                               struct argparse_flag *flag)
{
    return append_ptr((void ***)&cmd->flags, &cmd->n_flags, &cmd->cap_flags,
                      flag);
}

bool argparse_command_add_pos(struct argparse_command *cmd,
                              struct argparse_pos *pos)
{
    return append_ptr((void ***)&cmd->positionals, &cmd->n_pos, &cmd->cap_pos,
                      pos);
}
