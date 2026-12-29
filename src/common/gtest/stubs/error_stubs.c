/*
 * Copyright (c) 2024-2026 Thomas Hugo Williams
 * License MIT <https://opensource.org/licenses/MIT>
 */

#include <string.h>
#include <stdarg.h>

#include "error_stubs.h"

char error_msg[256];

MmResult error_init(ErrorState *error_state) { return kOk; }

void error_get_line_and_file(int *line, char *file_path) { }

MmResult error_throw(MmResult result) {
    strcpy(error_msg, mmresult_to_string(result));
    return result;
}

MmResult error_throw_ex(MmResult result, const char *msg, ...) {
    strcpy(error_msg, msg);
    return result;
}

MmResult error_throw_legacy(const char *msg, ...) {
    if (strcmp(msg, "$") == 0) {
        va_list args;
        va_start(args, msg);
        strcpy(error_msg, va_arg(args, const char *));
        va_end(args);
        return kOk;
    }
    strcpy(error_msg, msg);
    return kOk;
}

void error_set_callback(void (*fn)(void *), void *data) { }

void error_clear_callback() { }
