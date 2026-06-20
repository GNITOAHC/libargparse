/* test_flags.c - flag parsing: short/long, =value, attached, clusters, types.
 */

#include "argparse.h"
#include "test_runner.h"

int main(void)
{
    TEST_BEGIN();

    /* Long flag with separate value, short bool, and defaults. */
    {
        bool verbose = false;
        const char *output = "default.txt";
        int level = 1;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo", "-v", "--output", "out.txt", "--level", "5"};

        argparse_flag_bool(root, 'v', "verbose", &verbose, "verbose");
        argparse_flag_string(root, 'o', "output", &output, "output");
        argparse_flag_int(root, 'l', "level", &level, "level");

        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 6, argv));
        ASSERT(verbose, "verbose should be set");
        ASSERT_STR("out.txt", output);
        ASSERT_EQ_INT(5, level);
        argparse_free(p);
    }

    /* --output=value and -o=value and attached -ovalue. */
    {
        const char *a = "", *b = "", *c = "";
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo", "--first=AA", "-s=BB", "-tCC"};

        argparse_flag_string(root, 'f', "first", &a, "");
        argparse_flag_string(root, 's', "second", &b, "");
        argparse_flag_string(root, 't', "third", &c, "");

        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 4, argv));
        ASSERT_STR("AA", a);
        ASSERT_STR("BB", b);
        ASSERT_STR("CC", c);
        argparse_free(p);
    }

    /* Cluster of short booleans: -abc. */
    {
        bool a = false, b = false, c = false;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo", "-abc"};

        argparse_flag_bool(root, 'a', NULL, &a, "");
        argparse_flag_bool(root, 'b', NULL, &b, "");
        argparse_flag_bool(root, 'c', NULL, &c, "");

        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 2, argv));
        ASSERT(a && b && c, "all cluster bits set");
        argparse_free(p);
    }

    /* Double type and a value-taking flag ending a cluster. */
    {
        bool x = false;
        double ratio = 0.0;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo", "-xr", "1.5"};

        argparse_flag_bool(root, 'x', NULL, &x, "");
        argparse_flag_double(root, 'r', "ratio", &ratio, "");

        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 3, argv));
        ASSERT(x, "x set");
        ASSERT(ratio > 1.49 && ratio < 1.51, "ratio parsed");
        argparse_free(p);
    }

    /* Default kept when flag absent. */
    {
        int level = 42;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo"};

        argparse_flag_int(root, 'l', "level", &level, "");
        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 1, argv));
        ASSERT_EQ_INT(42, level);
        argparse_free(p);
    }

    /* Invalid integer value is rejected. */
    {
        int n = 0;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo", "--num", "notanumber"};

        argparse_set_print_errors(p, false);
        argparse_flag_int(root, 'n', "num", &n, "");
        ASSERT_EQ_INT(ARGPARSE_ERR_INVALID_VALUE, argparse_parse(p, 3, argv));
        argparse_free(p);
    }

    return TEST_END();
}
