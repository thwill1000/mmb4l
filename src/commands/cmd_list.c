/*-*****************************************************************************

MMBasic for Linux (MMB4L)

cmd_list.c

Copyright 2021-2026 Geoff Graham, Peter Mather and Thomas Hugo Williams.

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
   be displayed on the console at startup (additional copyright messages may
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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "../common/cstring.h"
#include "../common/display.h"
#include "../common/error.h"
#include "../common/keycodes.h"
#include "../common/logger.h"
#include "../common/mmb4l.h"
#include "../common/mmgetline.h"
#include "../common/parse.h"
#include "../common/program.h"
#include "../common/streamio.h"
#include "../common/utility.h"
#include "../core/Commands.h"
#include "../core/tokentbl.h"

#define ERROR_NOTHING_TO_LIST  error_throw_ex(kError, "Nothing to list")

void cmd_files_internal(const char *);      // cmd_files.c
MmResult cmd_graphics_list(const char *p);  // cmd_graphics.c
void cmd_option_list(const char *);         // cmd_option.c

static void ListProgram(const char *p, int all) {
    int width = -1, height = -1;
    ON_FAILURE_ERROR(display_get_size(false, &width, &height));
    int x = -1, y = -1;
    ON_FAILURE_ERROR(display_get_cursor_pos(false, &x, &y));

    char b[STRINGSIZE];
    char *pp;
    int ListCnt = 1;

    while(!(*p == 0 || *p == 0xff)) {                               // normally a LIST ends at the break so this is a safety precaution
        if(*p == T_NEWLINE) {
            p = llist(b, p);                                        // otherwise expand the line
            pp = b;
            while(*pp) {
                if (x >= width) ListNewLine(&ListCnt, all);
                (void) display_putc(*pp++);
            }
            ON_FAILURE_ERROR(display_flush());
            ListNewLine(&ListCnt, all);
            if(p[0] == 0 && p[1] == 0) break;                       // end of the listing ?
        }
    }
}

/**
 * LIST PROFILE, as on the Colour Maximite 2: each line of the program with the
 * times it ran and the average microseconds it took, from OPTION PROFILING ON.
 */
static MmResult cmd_list_profile(const char *p) {
    if (!parse_is_end(p)) return kUnexpectedText;
    if (CurrentLinePtr) return mmresult_ex(kError, "Invalid in a program");
    const char *q = ProgMemory;
    uint32_t count;
    int64_t ns;
    if (*q != T_NEWLINE || !profile_line_stats(q, &count, &ns)) {
        return mmresult_ex(kError, "Profiling not enabled");
    }
    char b[STRINGSIZE];
    char buf[64];
    int ListCnt = 1;
    while (!(*q == 0 || *q == 0xff)) {
        if (*q == T_NEWLINE) {
            (void) profile_line_stats(q, &count, &ns);
            if (count) {
                snprintf(buf, sizeof(buf), "%10u %10.1f  ", count, (double) ns / count / 1000.0);
            } else {
                snprintf(buf, sizeof(buf), "%10s %10s  ", "", "");
            }
            display_puts(buf);
            q = llist(b, q);
            // The loader's file and line note ends the line: the last "'|", as one
            // may also stand in a string constant.
            char *marker = NULL;
            for (char *m = strstr(b, "'|"); m; m = strstr(m + 1, "'|")) marker = m;
            if (marker) *marker = '\0';
            display_puts(b);
            ON_FAILURE_RETURN(display_flush());
            ListNewLine(&ListCnt, false);
            if (q[0] == 0 && q[1] == 0) break;
        } else {
            q++;
        }
    }
    return kOk;
}

/* qsort C-string comparison function */
static int cstring_cmp(const void *a, const void *b)  {
    const char **ia = (const char **)a;
    const char **ib = (const char **)b;
    return cstring_casecmp(*ia, *ib);
}

static MmResult cmd_list_tokens(const char *title, const struct s_tokentbl *primary,
                                const char **secondary) {
    int width = -1, height = -1;
    ON_FAILURE_RETURN(display_get_size(false, &width, &height));

    int num_primary = 0;
    struct s_tokentbl *ptok = (struct s_tokentbl *) primary;
    while (ptok->name[0] != '\0') {
        if (ptok->fptr != cmd_dummy) num_primary++;
        ptok++;
    }

    int num_secondary = 0;
    const char **ptr = secondary;
    while (*ptr++) num_secondary++;

    const int total = num_primary + num_secondary;

    char **tbl = (char **) GetTempMemory(total * sizeof(char *));
    char *storage = (char *) GetTempMemory(total * 20);

    // Initialise char pointers.
    for (int i = 0; i < total; ++i) {
        tbl[i] = storage + i * 20;
    }

    // Copy primary items.
    ptok = (struct s_tokentbl *) primary;
    for (int i = 0; ptok->name[0] != '\0' && ptok->fptr != cmd_dummy; ++i, ++ptok) {
        strcpy(tbl[i], ptok->name);
    }

    // Copy secondary items.
    char buf[STRINGSIZE];
    for (int i = num_primary; i < total; ++i) {
        sprintf(buf, "%s (*)", secondary[i - num_primary]);
        strcpy(tbl[i], buf);
    }

    // Sort the table.
    qsort(tbl, total, sizeof(char *), cstring_cmp);

    int step = width / 20;
    for (int i = 0; i < total; i += step) {
        for (int k = 0; k < step; k++) {
            if (i + k < total) {
                display_puts(tbl[i + k]);
                if (k != (step - 1))
                    for (int j = strlen(tbl[i + k]); j < 19; j++) display_puts(" ");
            }
        }
        display_puts("\r\n");
    }
    sprintf(buf, "Total of %d %s using %d slots\r\n\r\n", total, title, num_primary);
    display_puts(buf);

    return kOk;
}

/** LIST COMMANDS */
static MmResult cmd_list_commands(const char *p) {
    if (!parse_is_end(p)) return kUnexpectedText;
    const char *secondary_commands[] = {
            // "foo",
            // "bar",
            (char *) NULL };
    return cmd_list_tokens("commands", commandtbl, secondary_commands);
}

/** LIST {CSUB|CSUBS} [ALL] */
static MmResult cmd_list_csubs(const char *p) {
    const char *p2 = checkstring(p, "ALL");
    const bool all = p2;
    p2 = p2 ? p2 : p;
    if (!parse_is_end(p2)) return kUnexpectedText;
    if (!CurrentFile[0]) return mmresult_ex(kError, "Nothing to list");

    // Make sure we are looking at the latest (on disk) version of the program.
    ON_FAILURE_RETURN(program_load_file(CurrentFile));

    program_list_csubs(all);

    return kOk;
}

/** LIST FLASH [ALL] */
static MmResult cmd_list_flash(const char *p) {
    const char *p2 = checkstring(p, "ALL");
    const bool all = p2;
    p2 = p2 ? p2 : p;
    if (!parse_is_end(p2)) return kUnexpectedText;
    if (!CurrentFile[0]) return mmresult_ex(kError, "Nothing to list");

    // Make sure we are looking at the latest (on disk) version of the program.
    ON_FAILURE_RETURN(program_load_file(CurrentFile));

    ListProgram(ProgMemory, all);
    display_puts("\r\n");

    return kOk;
}

/** LIST FUNCTIONS */
static MmResult cmd_list_functions(const char *p) {
    if (!parse_is_end(p)) return kUnexpectedText;
    const char *secondary_functions[] = {
            // "foo",
            // "bar",
            (char *) NULL };
    return cmd_list_tokens("functions", tokentbl, secondary_functions);
}

// The name LIST VARIABLES shows. The data of a STATIC is shown as its SUB or
// FUNCTION, a dot and the variable's name.
static void list_variable_name(const struct s_vartbl *var, char *out, size_t out_sz) {
    char name[MAXVARLEN + 1] = { 0 };
    memcpy(name, var->name, MAXVARLEN);                             // not terminated at MAXVARLEN
    out[0] = '\0';
    if (var->owner > 0) {
        char routine[MAXVARLEN + 1] = { 0 };
        memcpy(routine, funtbl[var->owner - 1].name, MAXVARLEN);
        cstring_cat(out, routine, out_sz);
        cstring_cat(out, ".", out_sz);
    }
    cstring_cat(out, name, out_sz);
}

// Orders the variables by that name, then by level, then by slot, so that
// equal names such as a local in each level of a recursion are all listed.
static int list_variable_compare(const void *a, const void *b) {
    const int ia = *(const int *) a, ib = *(const int *) b;
    char na[2 * MAXVARLEN + 2], nb[2 * MAXVARLEN + 2];
    list_variable_name(&vartbl[ia], na, sizeof(na));
    list_variable_name(&vartbl[ib], nb, sizeof(nb));
    const int c = strcmp(na, nb);
    if (c != 0) return c;
    if (vartbl[ia].level != vartbl[ib].level) return vartbl[ia].level - vartbl[ib].level;
    return ia - ib;
}

/** LIST VARIABLES [ALL|GLOBAL|LOCAL|level%] */
static MmResult cmd_list_variables(const char *p) {
    getargs(&p, 1, DELIM_COMMA);
    int level = -1; // ALL
    if (argc == 1) {
        if (checkstring(argv[0], "ALL")) {
            // Do nothing, level = -1 is correct.
        } else if (checkstring(argv[0], "GLOBAL")) {
            level = 0;
        } else if (checkstring(argv[0], "LOCAL")) {
            level = LocalIndex;
        } else {
            level = getint(p, 0, 1000);
        }
    }

    char name[2 * MAXVARLEN + 3];
    char type[15];
    char dimensions[STRINGSIZE];
    static int order[MAXVARS];
    int nbr = 0;
    int count = 0;

    for (int i = 0; i < MAXVARS; ++i) {
        if (!vartbl[i].type) continue;
        if (level != -1 && level != vartbl[i].level) continue;
        order[nbr++] = i;
    }
    qsort(order, nbr, sizeof(order[0]), list_variable_compare);

    display_puts("+------------------------------------------------------------------------------+\r\n");
    display_puts("| Name                              | Type          | Level | Dimensions       |\r\n");
    display_puts("| --------------------------------- | ------------- | ----- | ---------------- |\r\n");
    for (int n = 0; n < nbr; ++n) {
        const struct s_vartbl *var = &vartbl[order[n]];
        list_variable_name(var, name, sizeof(name));

        // Add type extension to name.
        if (var->type & T_IMPLIED) {
            cstring_cat(name, "*", sizeof(name));
        } else {
            if (var->type & T_INT) cstring_cat(name, "%", sizeof(name));
            if (var->type & T_STR) cstring_cat(name, "$", sizeof(name));
            if (var->type & T_NBR) cstring_cat(name, "!", sizeof(name));
        }

        // Type.
        type[0] = '\0';
        if (var->type & T_CONST) cstring_cat(type, "CONST ", sizeof(type));
        if (var->type & T_PTR) cstring_cat(type, "PTR ", sizeof(type));
        if (var->type & T_INT) cstring_cat(type, "INT ", sizeof(type));
        if (var->type & T_STR) {
            cstring_cat(type, "STR ", sizeof(type));
            cstring_cat_int64(type, var->size, sizeof(type));
            cstring_cat(type, " ", sizeof(type));
        }
        if (var->type & T_NBR) cstring_cat(type, "NBR ", sizeof(type));
        type[strlen(type) - 1] = '\0'; // Remove trailing space.

        // Dimensions.
        dimensions[0] = '\0';
        if (var->dims[0] == 0) {
            cstring_cat(dimensions, "-", STRINGSIZE);
        } else {
            for (int j = 0; j < MAXDIM; ++j) {
                if (var->dims[j] == 0) break;
                if (j != 0) cstring_cat(dimensions, ",", STRINGSIZE);
                cstring_cat_int64(dimensions, var->dims[j], STRINGSIZE);
            }
        }

        sprintf(inpbuf, "| %-33s | %-13s | %-5d | %-16s | \r\n", name, type, var->level,
                dimensions);
        display_puts(inpbuf);
        count++;
    }
    if (count == 0) {
        sprintf(inpbuf, "| %-33s | %-13s | %-5d | %-16s | \r\n", "No variables declared", "", 0, "");
        display_puts(inpbuf);
    }
    display_puts("+------------------------------------------------------------------------------+\r\n");

    return kOk;
}

/** LIST [ALL] file$ */
static MmResult cmd_list_default(const char *p) {
    // LOG_FN_ENTRY("p=%s", p);

    int width = -1, height = -1;
    ON_FAILURE_RETURN(display_get_size(false, &width, &height));

    const char *p2 = checkstring(p, "ALL");
    const bool all = p2;
    p2 = p2 ? p2 : p;
    char *filename = GetTempStrMemory();
    if (parse_is_end(p2)) {
        if (!CurrentFile[0]) {
            return mmresult_ex(kError, "Nothing to list");
        } else if (FAILED(cstring_cpy(filename, CurrentFile, STRINGSIZE))) {
            return kFilenameTooLong;
        }
    } else {
        ON_FAILURE_RETURN(parse_filename(p2, filename, STRINGSIZE));
    }

    char line_buffer[STRINGSIZE];
    int list_count = 1;
    int fnbr = streamio_find_free();
    ON_FAILURE_RETURN(streamio_open(filename, "rb", fnbr));
    while (!streamio_eof(fnbr)) {
        memset(line_buffer, 0, STRINGSIZE);
        MMgetline(fnbr, line_buffer);
        for (size_t i = 0; i < strlen(line_buffer); i++) {
            if (line_buffer[i] == TAB) line_buffer[i] = ' ';
        }
        if (mmb_options.continuation_lines && (int) strlen(line_buffer) > width && width > 4) {
            // As on the PicoMite: a long line is split at a space or comma
            // into pieces that end with " _".
            const char *s = line_buffer;
            int len = strlen(s);
            const int n = width - 2;
            while (len > n) {
                int split = n - 1;
                while (split > 0 && s[split] != ' ' && s[split] != ',') split--;
                if (split == 0) split = n - 1;
                char piece[STRINGSIZE];
                memcpy(piece, s, split + 1);
                piece[split + 1] = '\0';
                display_puts(piece);
                display_puts(" _");
                ListNewLine(&list_count, all);
                s += split + 1;
                len -= split + 1;
            }
            display_puts(s);
        } else {
            display_puts(line_buffer);
            list_count += strlen(line_buffer) / width;
        }
        ListNewLine(&list_count, all);
    }

    // Ensure listing is followed by an empty line.
    if (strcmp(line_buffer, "") != 0) display_puts("\r\n");

    ON_FAILURE_LOG(streamio_close(fnbr));

    return display_flush();
}

void cmd_list(void) {
    const char *p;
    skipspace(cmdline);

    MmResult result = kOk;
    if ((p = checkstring(cmdline, "COMMANDS"))) {
        result = cmd_list_commands(p);
    } else if ((p = checkstring(cmdline, "CSUB"))) {
        result = cmd_list_csubs(p);
    } else if ((p = checkstring(cmdline, "CSUBS"))) {
        result = cmd_list_csubs(p);
    } else if ((p = checkstring(cmdline, "FILES"))) {
        // LIST FILES
        cmd_files_internal(p);
    } else if ((p = checkstring(cmdline, "FLASH"))) {
        result = cmd_list_flash(p);
    } else if ((p = checkstring(cmdline, "FUNCTIONS"))) {
        result = cmd_list_functions(p);
    } else if ((p = checkstring(cmdline, "GRAPHICS"))) {
        // LIST GRAPHICS
        result = cmd_graphics_list(p);
    } else if ((p = checkstring(cmdline, "PROFILE"))) {
        result = cmd_list_profile(p);
    } else if ((p = checkstring(cmdline, "OPTIONS"))) {
        // LIST OPTIONS
        cmd_option_list(p);
    } else if ((p = checkstring(cmdline, "VARIABLES"))) {
        cmd_list_variables(p);
    } else if ((p = checkstring(cmdline, "VARS"))) {
        result = cmd_list_variables(p);
    } else {
        result = cmd_list_default(cmdline);
    }
    ON_FAILURE_ERROR(result);
}
