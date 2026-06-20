/* git_like.c - a Cobra-style command tree.
 *
 * Build: make examples
 * Try:   ./build/git_like commit -m "initial commit"
 *        ./build/git_like remote add origin https://example.com/repo.git
 *        ./build/git_like --help
 *        ./build/git_like remote --help
 */

#include <stdio.h>

#include "argparse.h"

/* Persistent flag shared by every command. */
static bool g_verbose;

/* commit -m <message> */
static const char *commit_message;

static int commit_main(argparse_context_t *ctx)
{
    (void)ctx;
    if (g_verbose) {
        printf("[verbose] recording commit\n");
    }
    printf("committed: %s\n", commit_message ? commit_message : "(no message)");
    return 0;
}

/* remote add <name> <url> */
static const char *remote_name;
static const char *remote_url;

static int remote_add_main(argparse_context_t *ctx)
{
    (void)ctx;
    if (g_verbose) {
        printf("[verbose] adding remote\n");
    }
    printf("remote '%s' -> %s\n", remote_name, remote_url);
    return 0;
}

int main(int argc, char **argv)
{
    argparse_t *parser = argparse_new("git-like", "A tiny git-like CLI.");
    argparse_command_t *root = argparse_root(parser);
    argparse_command_t *commit, *remote, *remote_add;
    argparse_flag_t *vf;
    int rc;

    /* A persistent flag available on every command. */
    vf = argparse_flag_bool(root, 'v', "verbose", &g_verbose, "verbose output");
    argparse_flag_persistent(vf, true);

    /* git-like commit -m <message> */
    commit = argparse_command_add(root, "commit", "Record changes");
    argparse_flag_string(commit, 'm', "message", &commit_message,
                         "commit message");
    argparse_command_set_handler(commit, commit_main);

    /* git-like remote add <name> <url> */
    remote = argparse_command_add(root, "remote", "Manage remotes");
    remote_add = argparse_command_add(remote, "add", "Add a remote");
    argparse_positional_string(remote_add, "name", &remote_name, "remote name");
    argparse_positional_string(remote_add, "url", &remote_url, "remote URL");
    argparse_command_set_handler(remote_add, remote_add_main);

    rc = argparse_run(parser, argc, argv);
    argparse_free(parser);
    return (rc < 0) ? 1 : rc;
}
