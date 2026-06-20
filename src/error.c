/* error.c - error message storage for the parser. */

#include <stdarg.h>
#include <stdio.h>

#include "internal.h"

/*
 * Format an error message into the parser's fixed-size buffer and return the
 * given status. Designed for tail calls like:
 *     return argparse_fail(p, ARGPARSE_ERR_UNKNOWN_FLAG, "unknown flag %s", a);
 */
argparse_status_t argparse_fail(struct argparse *parser,
                                argparse_status_t status, const char *fmt, ...)
{
    if (parser != NULL && fmt != NULL) {
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(parser->error, sizeof(parser->error), fmt, ap);
        va_end(ap);
    }
    return status;
}

const char *argparse_error(argparse_t *parser)
{
    if (parser == NULL) {
        return "";
    }
    return parser->error;
}
