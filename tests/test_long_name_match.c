/* test_long_name_match.c - long option names are matched in full, never
 * truncated or prefix-matched. Regression test for a bug where --name was
 * copied into a fixed 128-byte buffer and truncated before lookup, letting
 * --<valid-127-byte-name><extra> be accepted as the real flag.
 */

#include <string.h>

#include "argparse.h"
#include "test_runner.h"

int main(void)
{
    TEST_BEGIN();

    /* A short prefix of a registered long name must not match. */
    {
        bool out = false;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo", "--out"};

        argparse_set_print_errors(p, false);
        argparse_flag_bool(root, 0, "output", &out, "");
        ASSERT_EQ_INT(ARGPARSE_ERR_UNKNOWN_FLAG, argparse_parse(p, 2, argv));
        ASSERT(!out, "prefix --out must not set --output");
        argparse_free(p);
    }

    /* The exact name still matches. */
    {
        bool out = false;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[] = {"demo", "--output"};

        argparse_flag_bool(root, 0, "output", &out, "");
        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 2, argv));
        ASSERT(out, "exact --output sets the flag");
        argparse_free(p);
    }

    /* A 127-byte name with trailing junk must be rejected, not truncated into
     * a match. (127 is the old buffer's truncation boundary.) */
    {
        char longname[128];
        char tok[256];
        bool flag = false;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[2];

        memset(longname, 'a', 127);
        longname[127] = '\0';

        tok[0] = '-';
        tok[1] = '-';
        memset(tok + 2, 'a', 127);
        strcpy(tok + 129, "EXTRA");

        argparse_set_print_errors(p, false);
        argparse_flag_bool(root, 0, longname, &flag, "");
        argv[0] = "demo";
        argv[1] = tok;
        ASSERT_EQ_INT(ARGPARSE_ERR_UNKNOWN_FLAG, argparse_parse(p, 2, argv));
        ASSERT(!flag, "over-length token must not match the 127-byte flag");
        argparse_free(p);
    }

    /* A long name well past the old 128-byte cap still matches exactly,
     * proving there is no remaining length limit. */
    {
        char longname[200];
        char tok[202];
        bool flag = false;
        argparse_t *p = argparse_new("demo", "demo");
        argparse_command_t *root = argparse_root(p);
        char *argv[2];

        memset(longname, 'b', 199);
        longname[199] = '\0';

        tok[0] = '-';
        tok[1] = '-';
        memcpy(tok + 2, longname, 200); /* includes the terminator */

        argparse_flag_bool(root, 0, longname, &flag, "");
        argv[0] = "demo";
        argv[1] = tok;
        ASSERT_EQ_INT(ARGPARSE_OK, argparse_parse(p, 2, argv));
        ASSERT(flag, "199-byte long name matches exactly");
        argparse_free(p);
    }

    return TEST_END();
}
