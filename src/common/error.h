/*-*****************************************************************************

MMBasic for Linux (MMB4L)

error.h

Copyright 2021-2025 Geoff Graham, Peter Mather and Thomas Hugo Williams.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holders nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

4. The name MMBasic be used when referring to the interpreter in any
   documentation and promotional material and the original copyright message
   be displayed  on the console at startup (additional copyright messages may
   be added).

5. All advertising materials mentioning features or use of this software must
   display the following acknowledgement: This product includes software
   developed by Geoff Graham, Peter Mather and Thomas Hugo Williams.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*******************************************************************************/

#if !defined(MMB4L_ERROR_H)
#define MMB4L_ERROR_H

#include <inttypes.h>
#include <stdbool.h>
#include <stdarg.h>

#include "../Configuration.h" // for STRINGSIZE
#include "exit_codes.h"
#include "logger.h"
#include "mmresult.h"
#include "utility.h"

#define PROMPT_PATH  "<PROMPT>"

typedef struct {
   MmResult code;
   char file[STRINGSIZE];     // File that error was reported from.
   int line;                  // Line that error was reported from.
   int last_line;             // Line of the last error, kept for MM.ERRLINE; 0 if none.
   char message[MAXERRMSG];
   int skip;                  // How to handle error.
                              //   0 = abort
                              //  -1 = ignore
                              //  >0 = skip errors from this many statements
   bool override_line;        // Set to override automatic determination of line/file.
   void (*callback)(void *);  // Callback function to call before longjmp.
   void *callback_data;       // Data to pass to callback function.
} ErrorState;

extern ErrorState *mmb_error_state_ptr;
extern ErrorState mmb_normal_error_state;

void error_get_line_and_file(int *line, char *file_path);
MmResult error_init(ErrorState *error_state);
void error_set_message(MmResult error, const char *msg, va_list argp);
MmResult error_throw(MmResult result);
MmResult error_throw_ex(MmResult result, const char *msg, ...);
MmResult error_throw_legacy(const char *msg, ...);
uint8_t error_to_exit_code(MmResult result);

/** Registers a callback function to be called before longjmp(). */
void error_set_callback(void (*fn)(void *), void *data);

/** Clears callback function. */
void error_clear_callback();

/**
 * Checks that parameter x is non-null/true. If the check fails, logs an error
 * message with the function name, file, and line number, and returns
 * kInternalFault to the caller.
 *
 * Must only be used in functions that return MmResult.
 */
#define CHECK_PARAM(x)                                                                           \
    do {                                                                                         \
        if (!(x)) {                                                                              \
            return mmresult_ex(kInternalFault, "%s() parameter check failed: %s", __func__, #x); \
        }                                                                                        \
    } while (0)

#define CHECK_STATE(x)                                                                             \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            return mmresult_ex(kInternalFault, "%s:%d: state check failed: %s", __FILE__, __LINE__, \
                               #x);                                                                \
        }                                                                                          \
    } while (0)

#define ON_FAILURE_ERROR(x)  do { \
    const MmResult result__ = (x); \
    if (FAILED(result__)) { error_throw(result__); return; } \
} while (0)

#define ON_FAILURE_ERROR_EX(x, y)  do { \
    const MmResult result__ = (x); \
    if (FAILED(result__)) { error_throw(result__); return y; } \
} while (0)

#define ON_FAILURE_EXIT(x) do { \
    const MmResult result__ = (x); \
    if (FAILED(result__)) { fprintf(stderr, "%s\n", mmresult_to_string(result__)); exit(EX_FAIL); } \
} while (0)

#define ON_FAILURE_GOTO(x, label)  do { \
    const MmResult result__ = (x); \
    if (FAILED(result__)) { goto label; } \
} while (0)

#define ON_FAILURE_LOG(x)  do { \
    const MmResult result__ = (x); \
    if (FAILED(result__)) { LOG_ERROR("error: %s (%d)", mmresult_to_string(result__), result__); } \
} while (0)

#define ON_FAILURE_RETURN(x)  do { \
    const MmResult result__ = (x); \
    if (FAILED(result__)) { \
        LOG_FN_EXIT("result=%d", result__); \
        return result__; \
    } \
} while (0)

#define RETURN_VOID()  do { \
    LOG_FN_EXIT("void"); \
    return; \
} while (0)

#define RETURN_BOOL(x)  do { \
    const bool result__ = (x); \
    LOG_FN_EXIT("result=%s", result__ ? "true" : "false"); \
    return result__; \
} while (0)

#define RETURN_CHAR(x)  do { \
    const char result__ = (x); \
    LOG_FN_EXIT("result=%c", result__); \
    return result__; \
} while (0)

#define RETURN_INT(x)  do { \
    const int result__ = (x); \
    LOG_FN_EXIT("result=%d", result__); \
    return result__; \
} while (0)

#define RETURN_RESULT(x)  do { \
    const MmResult result__ = (x); \
    LOG_FN_EXIT("result=%d", result__); \
    return result__; \
} while (0)

#define RETURN_RESULT_EX(x, fmt, ...)  do { \
    const MmResult result__ = (x); \
    LOG_FN_EXIT("result=%d, " fmt, result__, ##__VA_ARGS__); \
    return result__; \
} while (0)

#define THROW_ERROR(x, y) { \
    const MmResult result__ = (x); \
    LOG_FN_EXIT("threw error: %s (%d)", mmresult_to_string(result__), result__); \
    error_throw(result__); \
    return y; \
}

#define THROW_ERROR_VOID(x) { \
    const MmResult result__ = (x); \
    LOG_FN_EXIT("threw error: %s (%d)", mmresult_to_string(result__), result__); \
    error_throw(result__); \
    return; \
}

#define INTERNAL_FAULT mmresult_ex(kInternalFault, "%s:%d internal fault", __FILE__, __LINE__)
#define INTERNAL_FAULT_EX(fmt, ...) \
    mmresult_ex(kInternalFault, "%s:%d internal fault: " fmt, __FILE__, __LINE__, ##__VA_ARGS__)

#define ERROR_ARGUMENT_COUNT              error_throw(kArgumentCount)
#define ERROR_ARRAY_NOT_SQUARE            error_throw_ex(kError, "Array must be square")
#define ERROR_ARRAY_SIZE_MISMATCH         error_throw_ex(kError, "Array size mismatch")
// fixed in PicoMite 6aa8870
#define ERROR_ARG_NOT_ARRAY(i)            error_throw_ex(kError, "Argument % must be an array", i)
#define ERROR_ARG_NOT_FLOAT_ARRAY(i)      error_throw_ex(kError, "Argument % must be a floating point array", i)
#define ERROR_ARG_NOT_INTEGER(i)          error_throw_ex(kError, "Argument % must be an integer", i)
// fixed in PicoMite 6aa8870
// A long string is a whole integer array: "Syntax" when findvar() found an
// element of one, such as a%(4), as the PicoMite's parseintegerarray() says.
#define ERROR_ON_LONGSTRING_ELEMENT(ptr) \
    do { \
        if ((vartbl[VarIndex].type & T_INT) && vartbl[VarIndex].dims[0] > 0 \
                && (const char *) (ptr) != vartbl[VarIndex].val.s) ERROR_SYNTAX; \
    } while (0)
#define ERROR_ARG_NOT_INTEGER_ARRAY(i)    error_throw_ex(kError, "Argument % must be an integer array", i)
#define ERROR_ARG_NOT_NUMBER(i)           error_throw_ex(kError, "Argument % must be a number", i)
#define ERROR_ARG_NOT_NUMBER_ARRAY(i)     error_throw_ex(kError, "Argument % must be a number array", i)
#define ERROR_ARG_NOT_2D_FLOAT_ARRAY(i)   error_throw_ex(kError, "Argument % must be a 2D floating point array", i)
#define ERROR_ARG_NOT_2D_NUMBER_ARRAY(i)  error_throw_ex(kError, "Argument % must be a 2D number array", i)
#define ERROR_CANNOT_CHANGE_A_CONSTANT    error_throw_ex(kError, "Cannot change a constant")
#define ERROR_COULD_NOT(s)                error_throw_ex(kError, "Could not $", s)
#define ERROR_DST_ARRAY_TOO_SMALL         error_throw_ex(kError, "Destination array too small")
#define ERROR_ENV_VAR_TOO_LONG            error_throw_ex(kStringTooLong, "Environment variable value too long")
#define ERROR_INTEGER_ARRAY_TOO_SMALL     error_throw_ex(kError, "Integer array too small")
#define ERROR_INVALID(s)                  error_throw_ex(kError, "Invalid $", s)
#define ERROR_INVALID_ARGUMENT            ERROR_INVALID("argument")
#define ERROR_INVALID_CHARACTER           ERROR_INVALID("character")
#define ERROR_INVALID_IN_PROGRAM          ERROR_INVALID("in a program")
// fixed in PicoMite 6aa8870
#define ERROR_INVALID_INTEGER_RANGE(i,j,k)  error_throw(mmresult_ex(kError, \
        "%" PRId64 " is invalid (valid is %" PRId64 " to %" PRId64 ")", \
        (int64_t) (i), (int64_t) (j), (int64_t) (k)))
#define ERROR_INVALID_OPTION_VALUE        ERROR_INVALID("value for option")
#define ERROR_INVALID_VARIABLE            ERROR_INVALID("variable")
#define ERROR_LINE_LENGTH                 error_throw_ex(kStringTooLong, "Line length")
#define ERROR_NOT_ALLOWED(s)              error_throw_ex(kError, "$ not allowed", s)
#define ERROR_NOT_SERIAL_PORT             error_throw_ex(kError, "Not a serial port")
#define ERROR_NUMBER_OUT_OF_BOUNDS        error_throw_ex(kError, "Number out of bounds")
#define ERROR_OUT_OF_MEMORY               error_throw(kOutOfMemory);
#define ERROR_OVERFLOW                    error_throw(kOverflow)
#define ERROR_PATH_TOO_LONG               error_throw(kFilenameTooLong);
#define ERROR_SIZE_MISMATCH               error_throw_ex(kError, "Size mismatch")
#define ERROR_STRING_LENGTH               error_throw(kStringLength)
#define ERROR_STRING_TOO_LONG             error_throw(kStringTooLong)
#define ERROR_SYNTAX                      error_throw(kSyntax)
#define ERROR_SYSTEM_COMMAND_FAILED       error_throw_ex(kError, "System command failed")
#define ERROR_UNIMPLEMENTED(s)            error_throw_ex(kUnimplemented, "Unimplemented: $", s)
#define ERROR_UNKNOWN_COMMAND             error_throw_ex(kSyntax, "Unknown command")
#define ERROR_UNKNOWN_OPTION              error_throw(kUnknownOption)
#define ERROR_UNKNOWN_SUBCOMMAND(s)       error_throw_ex(kSyntax, "Unknown $ subcommand", s)
#define ERROR_UNKNOWN_SUBFUNCTION(s)      error_throw_ex(kSyntax, "Unknown $ subfunction", s)
#define ERROR_UNKNOWN_TERMINAL_SIZE       error_throw_ex(kError, "Cannot determine terminal size")
#define ERROR_UNKNOWN_USER_ERROR          error_throw_ex(kError, "Unspecified error")
#define ERROR_UNSUPPORTED_FLAG(s)         error_throw_ex(kError, "Unsupported flag: $", s)

#endif
