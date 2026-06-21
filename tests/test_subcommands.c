/* test_subcommands.c - tree descent, persistent flags, handler dispatch. */

#include "argparse.h"
#include "test_runner.h"

static const char *g_message;
static bool g_committed;
static int g_remote_argc;

static int commit_handler(argparse_context_t *ctx)
{
    g_committed = true;
    (void)ctx;
    return 7;
}

static int remote_add_handler(argparse_context_t *ctx)
{
    g_remote_argc = ctx->argc;
    return 0;
}

static const char *g_seen_userdata;

static int userdata_handler(argparse_context_t *ctx)
{
    g_seen_userdata = (const char *)ctx->userdata;
    return 0;
}

int main(void)
{
    TEST_BEGIN();

    /* Descend into a subcommand and run its handler; verify its flag. */
    {
        argparse_t *p = argparse_new("git", "tiny git");
        argparse_command_t *root = argparse_root(p);
        argparse_command_t *commit;
        char *argv[] = {"git", "commit", "-m", "hello"};

        g_message = NULL;
        g_committed = false;

        commit = argparse_command_add(root, "commit", "record changes");
        argparse_flag_string(commit, 'm', "message", &g_message, "msg");
        argparse_command_set_handler(commit, commit_handler);

        ASSERT_EQ_INT(7, argparse_run(p, 4, argv));
        ASSERT(g_committed, "commit handler ran");
        ASSERT_STR("hello", g_message);
        argparse_free(p);
    }

    /* A subcommand is reachable through a registered alias. */
    {
        argparse_t *p = argparse_new("git", "tiny git");
        argparse_command_t *root = argparse_root(p);
        argparse_command_t *commit;
        char *argv[] = {"git", "ci"};

        g_committed = false;

        commit = argparse_command_add(root, "commit", "record changes");
        ASSERT(argparse_command_add_alias(commit, "ci"), "alias registered");
        argparse_command_set_handler(commit, commit_handler);

        ASSERT_EQ_INT(7, argparse_run(p, 2, argv));
        ASSERT(g_committed, "commit handler ran via alias");
        argparse_free(p);
    }

    /* Persistent (global) flag declared on root, used after the subcommand. */
    {
        bool verbose = false;
        argparse_t *p = argparse_new("git", "");
        argparse_command_t *root = argparse_root(p);
        argparse_command_t *commit;
        argparse_flag_t *vf;
        char *argv[] = {"git", "commit", "-v"};

        g_committed = false;
        vf = argparse_flag_bool(root, 'v', "verbose", &verbose, "");
        argparse_flag_persistent(vf, true);
        commit = argparse_command_add(root, "commit", "");
        argparse_command_set_handler(commit, commit_handler);

        ASSERT_EQ_INT(7, argparse_run(p, 3, argv));
        ASSERT(verbose, "persistent flag set on child");
        argparse_free(p);
    }

    /* Nested command (remote add) with leftover args after --. */
    {
        argparse_t *p = argparse_new("git", "");
        argparse_command_t *root = argparse_root(p);
        argparse_command_t *remote, *add;
        const char *name = "", *url = "";
        char *argv[] = {"git", "remote", "add", "origin", "http://x"};

        remote = argparse_command_add(root, "remote", "manage remotes");
        add = argparse_command_add(remote, "add", "add a remote");
        argparse_positional_string(add, "name", &name, "");
        argparse_positional_string(add, "url", &url, "");
        argparse_command_set_handler(add, remote_add_handler);

        ASSERT_EQ_INT(0, argparse_run(p, 5, argv));
        ASSERT_STR("origin", name);
        ASSERT_STR("http://x", url);
        argparse_free(p);
    }

    /* Per-command userdata overrides the parser-global value for its handler. */
    {
        argparse_t *p = argparse_new("git", "");
        argparse_command_t *root = argparse_root(p);
        argparse_command_t *commit, *status;

        argparse_set_userdata(p, (void *)"global");
        commit = argparse_command_add(root, "commit", "");
        argparse_command_set_userdata(commit, (void *)"commit-data");
        argparse_command_set_handler(commit, userdata_handler);
        status = argparse_command_add(root, "status", "");
        argparse_command_set_handler(status, userdata_handler);

        {
            char *argv[] = {"git", "commit"};
            g_seen_userdata = NULL;
            ASSERT_EQ_INT(0, argparse_run(p, 2, argv));
            ASSERT_STR("commit-data", g_seen_userdata); /* own value wins */
        }
        {
            char *argv[] = {"git", "status"};
            g_seen_userdata = NULL;
            ASSERT_EQ_INT(0, argparse_run(p, 2, argv));
            ASSERT_STR("global", g_seen_userdata); /* falls back to global */
        }
        argparse_free(p);
    }

    /* Unknown subcommand is reported. */
    {
        argparse_t *p = argparse_new("git", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"git", "bogus"};
        argparse_set_print_errors(p, false);
        argparse_command_add(root, "commit", "");
        ASSERT(argparse_run(p, 2, argv) < 0, "unknown command fails");
        argparse_free(p);
    }

    /* Leftover passthrough via -- reaches the handler context. */
    {
        argparse_t *p = argparse_new("tool", "");
        argparse_command_t *root = argparse_root(p);
        argparse_command_t *exec;
        char *argv[] = {"tool", "exec", "--", "ls", "-la"};

        g_remote_argc = -1;
        exec = argparse_command_add(root, "exec", "");
        argparse_command_set_handler(exec, remote_add_handler);
        ASSERT_EQ_INT(0, argparse_run(p, 5, argv));
        ASSERT_EQ_INT(2, g_remote_argc); /* ls, -la */
        argparse_free(p);
    }

    return TEST_END();
}
