/*-*****************************************************************************

MMBasic for Linux (MMB4L)

fun_linstr.c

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

#include "../common/mmb4l.h"

#include <string.h>

// Return a substring offset by a number of characters from the left (beginning) of the string.
// s$ = LEFT$( string$, nbr )
void fun_left(void) {
    int i;
    char *s;
    getargs(&ep, 3, DELIM_COMMA);

    if(argc != 3) error_throw_legacy("Argument count");
    s = GetTempStrMemory();                                         // this will last for the life of the command
    Mstrcpy(s, getstring(argv[0]));
    i = getint(argv[2], 0, MAXSTRLEN);
    if(i < *s) *s = i;                                              // truncate if it is less than the current string length
    sret = s;
    targ = T_STR;
}

/**
 * TRIM$(s$ [, mask$] [, where]): s$ without the characters of mask$ (default a
 * space) at its left (L, the default), right (R) or both ends (B), as on the
 * PicoMite. 'where' is the letter itself or a string beginning with it.
 */
void fun_trim(void) {
    getargs(&ep, 5, DELIM_COMMA);
    if (argc != 1 && argc != 3 && argc != 5) ERROR_ARGUMENT_COUNT;
    const char *source = getCstring(argv[0]);
    const char *mask = (argc >= 3 && *argv[2]) ? getCstring(argv[2]) : " ";
    char where = 'L';
    if (argc == 5) {
        if (checkstring(argv[4], "L")) {
            where = 'L';
        } else if (checkstring(argv[4], "R")) {
            where = 'R';
        } else if (checkstring(argv[4], "B")) {
            where = 'B';
        } else {
            where = *getCstring(argv[4]);
            if (where != 'L' && where != 'R' && where != 'B') ERROR_SYNTAX;
        }
    }
    int start = 0;
    int end = (int) strlen(source) - 1;
    if (where == 'L' || where == 'B') {
        while (start <= end && strchr(mask, source[start])) start++;
    }
    if (where == 'R' || where == 'B') {
        while (end >= start && strchr(mask, source[end])) end--;
    }
    g_string_rtn = GetTempStrMemory();
    g_string_rtn[0] = end - start + 1;
    memcpy(g_string_rtn + 1, source + start, end - start + 1);
    g_rtn_type = T_STR;
}
