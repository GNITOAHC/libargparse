/* convert.c - string-to-typed-value conversion for flags and positionals. */

#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "internal.h"

/*
 * Convert `text` into the slot pointed at by `out`, interpreted according to
 * `type`. Returns true on success. On failure the destination is left
 * unchanged. ARG_BOOL never reaches here through normal flag parsing (boolean
 * flags toggle without a value), but it is supported for completeness so that
 * "true"/"false"/"1"/"0" style strings can be accepted if needed.
 */
bool argparse_convert(arg_type_t type, const char *text, void *out)
{
    if (text == NULL || out == NULL) {
        return false;
    }

    switch (type) {
    case ARG_STRING:
        *(const char **)out = text;
        return true;

    case ARG_INT: {
        char *end;
        long value;
        errno = 0;
        value = strtol(text, &end, 10);
        if (end == text || *end != '\0' || errno == ERANGE) {
            return false;
        }
        if (value < INT_MIN || value > INT_MAX) {
            return false;
        }
        *(int *)out = (int)value;
        return true;
    }

    case ARG_DOUBLE: {
        char *end;
        double value;
        errno = 0;
        value = strtod(text, &end);
        if (end == text || *end != '\0' || errno == ERANGE) {
            return false;
        }
        *(double *)out = value;
        return true;
    }

    case ARG_BOOL: {
        bool *slot = (bool *)out;
        if (text[0] == '1' && text[1] == '\0') {
            *slot = true;
            return true;
        }
        if (text[0] == '0' && text[1] == '\0') {
            *slot = false;
            return true;
        }
        return false;
    }
    }

    return false;
}
