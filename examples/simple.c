/* simple.c - flags + positionals without subcommands.
 *
 * Build: make examples
 * Try:   ./build/simple -v -o out.txt input.txt
 *        ./build/simple --help
 */

#include <stdio.h>

#include "argparse.h"

int main(int argc, char **argv)
{
    bool verbose = false;
    const char *output = "a.out";
    int level = 1;
    const char *input = NULL;

    argparse_t *parser = argparse_new("simple", "A small example program.");
    argparse_command_t *root = argparse_root(parser);
    argparse_pos_t *in;
    argparse_status_t status;

    argparse_flag_bool(root, 'v', "verbose", &verbose, "enable verbose output");
    argparse_flag_string(root, 'o', "output", &output, "output file path");
    argparse_flag_int(root, 'l', "level", &level, "optimization level");
    in = argparse_positional_string(root, "input", &input, "input file");
    argparse_positional_required(in, true);

    status = argparse_parse(parser, argc, argv);
    if (status == ARGPARSE_HELP_REQUESTED) {
        argparse_free(parser);
        return 0;
    }
    if (status != ARGPARSE_OK) {
        argparse_free(parser);
        return 1;
    }

    printf("input   = %s\n", input);
    printf("output  = %s\n", output);
    printf("level   = %d\n", level);
    printf("verbose = %s\n", verbose ? "yes" : "no");

    argparse_free(parser);
    return 0;
}
