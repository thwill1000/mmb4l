/*-*****************************************************************************

MMBasic for Linux (MMB4L)

MMBasic.h

Copyright 2011-2026 Geoff Graham, Peter Mather and Thomas Hugo Williams.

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

#if !defined(MMBASIC_H)
#define MMBASIC_H

#include <ctype.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <SDL_atomic.h>

#include "../Configuration.h"
#include "../common/mmresult.h"
#include "../common/options.h"

// Types used to define an item of data. Often they are ORed together.
// Used in tokens, variables and arguments to functions
#define T_NOTYPE       0                            // type not set or discovered
#define T_NBR       0x01                            // number (or float) type
#define T_STR       0x02                            // string type
#define T_INT       0x04                            // 64 bit integer type
#define T_PTR       0x08                            // the variable points to another variable's data
#define T_IMPLIED   0x10                            // the variables type does not have to be specified with a suffix
#define T_CONST     0x20                            // the contents of this variable cannot be changed

#define TypeMask(a) ((a) & (T_NBR | T_INT | T_STR)) // macro to isolate the variable type bits

// types of tokens.  These are or'ed with the data types above to fully define a token
#define T_INV       0                               // an invalid token
#define T_NA        0                               // an invalid token
#define T_CMD       0x10                            // a command
#define T_OPER      0x20                            // an operator
#define T_FUN       0x40                            // a function (also used for a function that can operate as a command)
#define T_FNA       0x80                            // a function that has no arguments

// flags used in the program lines
#define T_CMDEND    0                               // end of a command
#define T_NEWLINE   1                               // Single byte indicating the start of a new line
#define T_LINENBR   2                               // three bytes for a line number
#define T_LABEL     3                               // variable length indicating a label

// these constants are used in the second argument of the findvar() function, they should be or'd together
#define V_FIND              0x0000                    // a straight forward find, if the variable is not found it is created and set to zero
#define V_NOFIND_ERR        0x0200                    // throw an error if not found
#define V_NOFIND_NULL       0x0400                    // return a null pointer if not found
#define V_DIM_VAR           0x0800                    // dimension an array
#define V_LOCAL             0x1000                    // create a local variable
#define V_EMPTY_OK          0x2000                    // allow an empty array variable.  ie, var()
#define V_FUNCT             0x4000                    // we are defining the name of a function

// these flags are used in the last argument in expression()
#define E_NOERROR           true
#define E_ERROR             0
#define E_DONE_GETVAL       0b10

// this flag is used to signal that automatic precision is to be used in FloatToStr()
#define STR_AUTO_PRECISION  999

extern int VarIndex;                                  // index of the current variable.  set after the findvar() function has found/created a variable
extern int LocalIndex;                                // used to track the level of local variables

#define MAXLINENBR          65001                                   // maximim acceptable line number

// skip whitespace
// finishes with x pointing to the next non space char
#define skipspace(x)    while(*x == ' ') x++

// skip to the next element
// finishes pointing to the zero char that preceeds an element
#define skipelement(x)  while(*x) x++

// skip to the next line
// skips text and and element separators until it is pointing to the zero char marking the start of a new line.
// the next byte will be either the newline token or zero char if end of program
#define skipline(x)     while(!(x[-1] == 0 && (x[0] == T_NEWLINE || x[0] == 0)))x++

// find a token
// finishes pointing to the token or zero char if not found in the line
#define findtoken(x)    while(*x != (tkn) && *x)x++

#define isnamestart(c)  (isalpha(c) || c == '_')                    // true if valid start of a variable name
#define isnamechar(c)   (isalnum(c) || c == '_' || c == '.')        // true if valid part of a variable name
#define isnameend(c)    (isalnum(c) || c == '_' || c == '.' || c == '$' || c == '!' || c == '%')        // true if valid at the end of a variable name

// this macro will allocate temporary memory space and build an argument table in it
// x = pointer to the basic text to be split up (char *)
// y = maximum number of args (will throw an error if exceeded) (int)
// s = a string of characters to be used in detecting where to split the text (char *)
#define ARGBUF_SIZE  STRINGSIZE + STRINGSIZE/2
#define getargs(x, y, s) char argbuf[ARGBUF_SIZE]; char *argv[y]; int argc; makeargs(x, y, argbuf, argv, &argc, s)

#define has_arg(x)  ((argc >= (x) + 1) && *argv[(x)])

extern SDL_atomic_t MMAbort;                    // Accessed by main + keybuf threads
extern jmp_buf mark;                            // longjump to recover from an error

extern int ProgMemSize;

extern int NextData;                            // used to track the next item to read in DATA & READ stmts
extern const char *NextDataLine;                // used to track the next line to read in DATA & READ stmts
extern const char *CurrentLinePtr;              // pointer to the current line being executed
extern const char *ContinuePoint;               // Where to continue from if using the continue statement

extern char inpbuf[];                           // used to store user keystrokes until we have a line
extern char tknbuf[];                           // used to store the tokenised representation of the users input line
extern char lastcmd[];                          // used to store the command history in case the user uses the up arrow at the command prompt

extern MMFLOAT farg1, farg2, fret;              // Global floating point variables used by operators
extern MMINTEGER iarg1, iarg2, iret;            // Global integer variables used by operators
extern char *sarg1, *sarg2, *sret;              // Global string pointers used by operators
extern int targ;                                // Global type of argument (string or MMFLOAT) returned by an operator

typedef uint16_t CommandToken;
typedef uint16_t FunctionToken;
typedef FunctionToken DelimType;

extern CommandToken cmdtoken;                   // Token number of the command
extern const char *cmdline;                     // Command line terminated with a zero char and trimmed of spaces
extern const char *nextstmt;                    // Pointer to the next statement to be executed.
extern const char *ep;                          // Pointer to the argument to a function

extern const DelimType DELIM_COMMA[];
extern const DelimType DELIM_BRA_COMMA[];

                                                // require extra byte to store optional type suffix
extern char CurrentSubFunName[MAXVARLEN + 2];   // the name of the current sub or fun
extern char CurrentInterruptName[MAXVARLEN + 2];// the name of the current interrupt function

// used for the trace function
extern bool TraceOn;
extern const char *TraceBuff[TRACE_BUFF_SIZE];  // TRACE_BUFF_SIZE defined in 'Configuration.h'
extern int TraceBuffIndex;

typedef struct {
    bool exiting;
    uint8_t exit_code;
    OptionsSimulate default_simulate;
} MmBasicState;

extern MmBasicState mmb_state;

MmResult InitBasic(void);

int32_t FloatToInt32(MMFLOAT x);
MMINTEGER FloatToInt64(MMFLOAT x);

void makeargs(const char **tp, int maxargs, char *argbuf, char *argv[], int *argc,
              const DelimType *delim);
void *findvar(const char *, int);
void erasearray(char *n);
void ClearVars(int level);
void ClearStack(void);
MmResult ClearRuntime(void);
extern uint64_t mmb_flags;  // FLAG(), FLAGS, MM.FLAGS
extern char mmb_end_command[];  // END cmd$, run at the prompt
extern bool mmb_option_escape;  // OPTION ESCAPE, MM.ESC
extern bool mmb_option_milliseconds;  // OPTION MILLISECONDS: TIME$ as HH:MM:SS.mmm

// OPTION PROFILING and LIST PROFILE
extern bool mmb_profiling;
MmResult profile_enable(bool on);
void profile_reset(void);
MmResult profile_line(const char *p);
void profile_command(CommandToken cmd);
void profile_sub_enter(int index, int level);
void profile_sub_leave(int level);
void profile_report(void);
bool profile_line_stats(const char *p, uint32_t *count, int64_t *ns);
MmResult SwitchPlatform(OptionsSimulate platform);
void *DoExpression(const char *p, int *t);
const char *evaluate(const char *p, MMFLOAT *fa, MMINTEGER *ia, char **sa, int *ta, int noerror);
const char *doexpr(const char *p, MMFLOAT *fa, MMINTEGER *ia, char **sa, FunctionToken *oo, int *t);
MMFLOAT getnumber(const char *p);
MMINTEGER getinteger(const char *p);
MMINTEGER getint(const char *p, MMINTEGER min, MMINTEGER max);
char *getstring(const char *p);
void tokenise(int console);
void ExecuteProgram(const char *);
void SaveProgramToFlash(char *pm, int msg);
//void AddProgramLine(int append);
char *findline(int, int);
const char *findlabel(const char *labelptr);
const char *skipvar(const char *p, int noerror);
const char *skipexpression(const char *p);
const char *GetNextCommand(const char *p, const char **CLine, const char *EOFMsg);
int FunctionType(char *p);
const char *getclosebracket(const char *p);
void makeupper(char *p);
void checkend(const char *p);
const char *GetIntAddress(const char *p);
const char *GetIntAddressOrNull(const char *p);
#define checkstring  parse_check_string
int GetLineLength(char *p);
char *MtoC(char *p);
char *CtoM(char *p);
MmResult Mstrcpy(char *dest, const char *src);
void Mstrcat(char *dest, const char *src);
int Mstrcmp(const char *s1, const char *s2);
char *getCstring(const char *p);
int IsValidLine(int line);
void InsertLastcmd(char *s);
int CountLines(const char *target);
void DefinedSubFun(int iscmd, const char *cmd, int index, MMFLOAT *fa, MMINTEGER *i64, char **sa, int *t);
int FindSubFun(const char *p, uint8_t type);
MmResult PrepareProgram(bool abort_on_error);
void IntToStrPad(char *p, MMINTEGER nbr, signed char padch, int maxch, int radix);
void IntToStr(char *strr, MMINTEGER nbr, unsigned int base);
void FloatToStr(char *p, MMFLOAT f, int m, int n, unsigned char ch);
const char *CheckIfTypeSpecified(const char *p, int *type, int AllowDefaultType);
void getargaddress(char *p, MMINTEGER **ip, MMFLOAT **fp, int *n);
MmResult get_current_function_name(char *buf, size_t buf_sz);

/**
 * Peforms "background" tasks:
 *  - check for an abort (CTRL-C)
 *  - pump for console input
 *  - pump for serial port input
 *  - pump for events
 *  - refresh graphics windows
 *  - perform audio background tasks
 */
void perform_background_tasks();

#endif // #if !defined(MMBASIC_H)
