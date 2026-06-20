/* test_positional.c - positional ordering, types, required, leftover. */

#include "argparse.h"
#include "test_runner.h"

static int g_leftover_argc;
static const char *g_leftover0;

static int capture_leftover(argparse_context_t *ctx)
{
    g_leftover_argc = ctx->argc;
    g_leftover0 = (ctx->argc > 0) ? ctx->argv[0] : NULL;
    return 0;
}

int main(void)
{
    TEST_BEGIN();

    /* Two positionals filled in order, mixed with a flag. */
    {
        const char *src = "", *dst = "";
        bool force = false;
        argparse_t *p = argparse_new("cp", "copy");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"cp", "a.txt", "-f", "b.txt"};

        argparse_flag_bool(root, 'f', "force", &force, "");
        argparse_positional_string(root, "src", &src, "");
        argparse_positional_string(root, "dst", &dst, "");

        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 4, argv));
        ASSERT_STR("a.txt", src);
        ASSERT_STR("b.txt", dst);
        ASSERT(force, "force set");
        argparse_free(p);
    }

    /* Typed positional. */
    {
        int count = 0;
        argparse_t *p = argparse_new("rep", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"rep", "7"};

        argparse_positional_int(root, "count", &count, "");
        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 2, argv));
        ASSERT_EQ_INT(7, count);
        argparse_free(p);
    }

    /* Missing required positional. */
    {
        const char *name = "";
        argparse_t *p = argparse_new("greet", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"greet"};
        argparse_pos_t *pos;

        argparse_set_print_errors(p, false);
        pos = argparse_positional_string(root, "name", &name, "");
        argparse_positional_required(pos, true);
        ASSERT_EQ_INT(ARGPARSE_ERR_MISSING_REQUIRED,
                      argparse_parse(p, 1, argv));
        argparse_free(p);
    }

    /* Operands beyond the declared positionals become leftover, even without
     * a `--` separator. */
    {
        const char *only = "";
        argparse_t *p = argparse_new("one", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"one", "x", "y"};

        g_leftover_argc = -1;
        g_leftover0 = NULL;
        argparse_positional_string(root, "only", &only, "");
        argparse_command_set_handler(root, capture_leftover);

        ASSERT_EQ_INT(0, argparse_run(p, 3, argv));
        ASSERT_STR("x", only);          /* the declared positional is filled */
        ASSERT_EQ_INT(1, g_leftover_argc); /* "y" spills into leftover */
        ASSERT_STR("y", g_leftover0);
        argparse_free(p);
    }

    return TEST_END();
}
