/* help.c - usage and help text generation. */

#include <stdio.h>
#include <string.h>

#include "internal.h"

/* Build a "prog sub subsub" command path by walking up to the root. */
static void print_command_path(const struct argparse_command *cmd, FILE *out)
{
    if (cmd->parent != NULL) {
        print_command_path(cmd->parent, out);
        fputc(' ', out);
    }
    fputs(cmd->name, out);
}

/* Does any ancestor expose a persistent flag? Used to decide on an options
 * placeholder when the command itself declares none. */
static bool has_any_flag(const struct argparse_command *cmd)
{
    const struct argparse_command *node;
    for (node = cmd; node != NULL; node = node->parent) {
        if (node->n_flags > 0) {
            return true;
        }
    }
    return false;
}

void argparse_print_usage(argparse_command_t *cmd, FILE *out)
{
    size_t i;
    if (cmd == NULL) {
        return;
    }

    fputs("Usage: ", out);
    print_command_path(cmd, out);

    if (has_any_flag(cmd)) {
        fputs(" [options]", out);
    }
    if (cmd->n_children > 0) {
        fputs(" <command>", out);
    }
    for (i = 0; i < cmd->n_pos; i++) {
        const struct argparse_pos *pos = cmd->positionals[i];
        if (pos->required) {
            fprintf(out, " <%s>", pos->name);
        } else {
            fprintf(out, " [%s]", pos->name);
        }
    }
    fputc('\n', out);
}

/* Render the "-o, --output" label for a flag into `buf`. */
static void format_flag_label(const struct argparse_flag *flag, char *buf,
                              size_t size)
{
    if (flag->short_name != 0 && flag->long_name != NULL) {
        snprintf(buf, size, "-%c, --%s", flag->short_name, flag->long_name);
    } else if (flag->short_name != 0) {
        snprintf(buf, size, "-%c", flag->short_name);
    } else {
        snprintf(buf, size, "    --%s", flag->long_name);
    }
}

/* Print a flag's value-type hint, e.g. " <int>", for non-boolean flags. */
static const char *type_hint(arg_type_t type)
{
    switch (type) {
    case ARG_INT:
        return " <int>";
    case ARG_DOUBLE:
        return " <float>";
    case ARG_STRING:
        return " <string>";
    case ARG_BOOL:
    default:
        return "";
    }
}

/* Print one labelled line, padding the label to a fixed column. */
static void print_item(FILE *out, const char *label, const char *help)
{
    fprintf(out, "  %-22s  %s\n", label, (help != NULL) ? help : "");
}

void argparse_print_help(argparse_command_t *cmd, FILE *out)
{
    size_t i;
    if (cmd == NULL) {
        return;
    }

    argparse_print_usage(cmd, out);

    if (cmd->help != NULL) {
        fprintf(out, "\n%s\n", cmd->help);
    }

    if (cmd->n_pos > 0) {
        fputs("\nArguments:\n", out);
        for (i = 0; i < cmd->n_pos; i++) {
            const struct argparse_pos *pos = cmd->positionals[i];
            print_item(out, pos->name, pos->help);
        }
    }

    if (cmd->n_children > 0) {
        fputs("\nCommands:\n", out);
        for (i = 0; i < cmd->n_children; i++) {
            const struct argparse_command *child = cmd->children[i];
            char label[160];
            size_t a;
            int n = snprintf(label, sizeof(label), "%s", child->name);
            for (a = 0; a < child->n_aliases && n > 0 && (size_t)n < sizeof(label);
                 a++) {
                n += snprintf(label + n, sizeof(label) - (size_t)n, ", %s",
                              child->aliases[a]);
            }
            print_item(out, label, child->help);
        }
    }

    /* Options: own flags, inherited persistent flags, then auto-injected
     * -h/--help unless the user declared their own. */
    bool show_auto_help = argparse_flag_find_short(cmd, 'h') == NULL &&
                          argparse_flag_find_long(cmd, "help") == NULL;

    if (has_any_flag(cmd) || show_auto_help) {
        const struct argparse_command *node;
        bool printed_header = false;

        for (node = cmd; node != NULL; node = node->parent) {
            for (i = 0; i < node->n_flags; i++) {
                const struct argparse_flag *flag = node->flags[i];
                char label[160];

                if (node != cmd && !flag->persistent) {
                    continue;
                }
                if (!printed_header) {
                    fputs("\nOptions:\n", out);
                    printed_header = true;
                }

                {
                    char base[140];
                    format_flag_label(flag, base, sizeof(base));
                    snprintf(label, sizeof(label), "%s%s", base,
                             type_hint(flag->type));
                }
                print_item(out, label, flag->help);
            }
        }

        if (show_auto_help) {
            if (!printed_header) {
                fputs("\nOptions:\n", out);
            }
            print_item(out, "-h, --help", "Show this help message and exit");
        }
    }
}
