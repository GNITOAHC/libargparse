/* test_parse_rules.c - `--`, unknown flags, missing values, required flags. */

#include "argparse.h"
#include "test_runner.h"

int main(void)
{
    TEST_BEGIN();

    /* `--` stops option parsing; the rest fill positionals / leftover. */
    {
        const char *first = "";
        bool v = false;
        argparse_t *p = argparse_new("run", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"run", "-v", "--", "-v", "plain"};

        argparse_flag_bool(root, 'v', "verbose", &v, "");
        argparse_positional_string(root, "first", &first, "");

        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 5, argv));
        ASSERT(v, "verbose from before --");
        ASSERT_STR("-v", first); /* the -v after -- is a literal operand */
        argparse_free(p);
    }

    /* Unknown flag. */
    {
        argparse_t *p = argparse_new("x", "");
        char *argv[] = {"x", "--nope"};
        argparse_set_print_errors(p, false);
        ASSERT_EQ_INT(ARGPARSE_ERR_UNKNOWN_FLAG, argparse_parse(p, 2, argv));
        argparse_free(p);
    }

    /* Missing value for a value-taking flag. */
    {
        const char *o = "";
        argparse_t *p = argparse_new("x", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"x", "--output"};
        argparse_set_print_errors(p, false);
        argparse_flag_string(root, 'o', "output", &o, "");
        ASSERT_EQ_INT(ARGPARSE_ERR_MISSING_VALUE, argparse_parse(p, 2, argv));
        argparse_free(p);
    }

    /* Missing required flag. */
    {
        const char *o = "";
        argparse_t *p = argparse_new("x", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"x"};
        argparse_flag_t *f;
        argparse_set_print_errors(p, false);
        f = argparse_flag_string(root, 'o', "output", &o, "");
        argparse_flag_required(f, true);
        ASSERT_EQ_INT(ARGPARSE_ERR_MISSING_REQUIRED,
                      argparse_parse(p, 1, argv));
        argparse_free(p);
    }

    /* A lone dash is an operand, not a flag. */
    {
        const char *path = "";
        argparse_t *p = argparse_new("cat", "");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"cat", "-"};
        argparse_positional_string(root, "path", &path, "");
        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 2, argv));
        ASSERT_STR("-", path);
        argparse_free(p);
    }

    return TEST_END();
}
