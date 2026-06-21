/* argparse.c - parser lifecycle and the public parse/run entry points. */

#include <stdio.h>
#include <stdlib.h>

#include "internal.h"

argparse_t *argparse_new(const char *prog, const char *description)
{
    struct argparse *parser = calloc(1, sizeof(*parser));
    if (parser == NULL) {
        return NULL;
    }
    parser->root = argparse_command_new_root(prog, description);
    if (parser->root == NULL) {
        free(parser);
        return NULL;
    }
    parser->auto_help = true;
    parser->print_errors = true;
    return parser;
}

void argparse_free(argparse_t *parser)
{
    if (parser == NULL) {
        return;
    }
    argparse_command_free(parser->root);
    free(parser);
}

argparse_command_t *argparse_root(argparse_t *parser)
{
    return (parser != NULL) ? parser->root : NULL;
}

void argparse_set_userdata(argparse_t *parser, void *userdata)
{
    if (parser != NULL) {
        parser->userdata = userdata;
    }
}

void argparse_set_auto_help(argparse_t *parser, bool enabled)
{
    if (parser != NULL) {
        parser->auto_help = enabled;
    }
}

void argparse_set_print_errors(argparse_t *parser, bool enabled)
{
    if (parser != NULL) {
        parser->print_errors = enabled;
    }
}

argparse_status_t argparse_parse(argparse_t *parser, int argc, char **argv)
{
    struct argparse_command *matched;
    argparse_context_t ctx;
    argparse_status_t status;

    if (parser == NULL) {
        return ARGPARSE_ERR_NOMEM;
    }

    status = argparse_parse_tree(parser, argc, argv, false, &matched, &ctx);
    if (status != ARGPARSE_OK && status != ARGPARSE_HELP_REQUESTED &&
        parser->print_errors) {
        fprintf(stderr, "%s: %s\n", parser->root->name, parser->error);
    }
    return status;
}

int argparse_run(argparse_t *parser, int argc, char **argv)
{
    struct argparse_command *matched;
    argparse_context_t ctx;
    argparse_status_t status;

    if (parser == NULL) {
        return ARGPARSE_ERR_NOMEM;
    }

    status = argparse_parse_tree(parser, argc, argv, true, &matched, &ctx);
    if (status == ARGPARSE_HELP_REQUESTED) {
        return 0;
    }
    if (status != ARGPARSE_OK) {
        if (parser->print_errors) {
            fprintf(stderr, "%s: %s\n", parser->root->name, parser->error);
        }
        return -(int)status;
    }

    /* Resolve userdata: the matched command's own value, or the nearest
     * ancestor's, falling back to the parser-global one. */
    {
        struct argparse_command *node;
        ctx.userdata = parser->userdata;
        for (node = matched; node != NULL; node = node->parent) {
            if (node->userdata != NULL) {
                ctx.userdata = node->userdata;
                break;
            }
        }
    }
    if (matched->handler != NULL) {
        return matched->handler(&ctx);
    }

    /* No handler on the matched command: show its help so the user sees the
     * available subcommands instead of silent success. */
    argparse_print_help(matched, stdout);
    return 0;
}
