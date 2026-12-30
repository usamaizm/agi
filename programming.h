#ifndef PROGRAMMING_H
#define PROGRAMMING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "module.h"
#include "port.h"

#define MAX_PROGRAMS 16
#define MAX_VARIABLES 32
#define MAX_FUNCTIONS 8
#define MAX_CODE_LINES 128
#define PROGRAM_NAME_MAX 32

typedef enum {
    LANG_C = 1,
    LANG_PYTHON = 2,
    LANG_JAVASCRIPT = 3,
    LANG_BASIC = 4
} ProgrammingLanguage;

typedef struct {
    char name[PROGRAM_NAME_MAX];
    ProgrammingLanguage language;
    char code[MAX_CODE_LINES][64];
    int code_lines;
    bool compiled;
    bool running;
    time_t created_at;
    int execution_count;
} Program;

typedef struct {
    char name[24];
    char type[16];
    float value;
    bool initialized;
} Variable;

typedef struct {
    char name[24];
    char params[8][16];
    int param_count;
    int start_line;
    bool defined;
} Function;

typedef struct {
    Program programs[MAX_PROGRAMS];
    int program_count;
    int active_program;

    Variable variables[MAX_VARIABLES];
    int variable_count;

    Function functions[MAX_FUNCTIONS];
    int function_count;

    int total_execution_errors;
    int successful_executions;
    time_t last_execution_time;
} ProgrammingState;

void programming_init(void* state);
void programming_run(void* state);
void programming_cleanup(void* state);

/* Records a program exactly and selects it; a duplicate
 * name or a language outside 1..4 records nothing, and a
 * name that does not fit whole is never truncated into a
 * collision. */
int programming_create_program(ProgrammingState* p, const char* name, ProgrammingLanguage lang);
/* Appends a line to the selected program exactly; a line
 * that does not fit whole rejects instead of truncating. */
int programming_add_code_line(ProgrammingState* p, const char* line);
/* Refused (-1, compiled and error counts untouched) until
 * a real compiler exists; compiling used to claim success
 * for any text without an "ERROR" prefix. */
int programming_compile(ProgrammingState* p, int program_index);
/* Refused (-1, counts untouched) until a real interpreter
 * exists; running used to count a successful execution
 * nothing performed. */
int programming_run_program(ProgrammingState* p, int program_index);
/* Records running=false exactly for a recorded program. */
int programming_stop_program(ProgrammingState* p, int program_index);

int programming_set_variable(ProgrammingState* p, const char* name, const char* type, float value);
/* Exact recorded value, or NaN when unrecorded/NULL. */
float programming_get_variable(ProgrammingState* p, const char* name);
int programming_define_function(ProgrammingState* p, const char* name, const char** params, int param_count);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * program descriptor exactly with execution totals; an
 * empty name records totals only. Code contents are
 * unreported (zeroed) and never fabricated or used;
 * nothing is compiled or run by message. */
typedef struct {
    char name[PROGRAM_NAME_MAX];   /* zero-padded; empty = totals only */
    int32_t language;              /* 1..4 when name nonempty */
    int32_t code_lines;            /* 0..MAX_CODE_LINES */
    int32_t compiled;              /* exactly 0/1 */
    int32_t running;               /* exactly 0/1, implies compiled */
    int32_t execution_count;       /* >= 0 */
    int32_t total_execution_errors;/* >= 0 */
    int32_t successful_executions; /* >= 0 */
} ProgrammingReportMsg;

/* Real handler (dummy-handler tranche 38): MSG_NOTIFY
 * ProgrammingReportMsg appends the producer-reported
 * program exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */

#define PROGRAMMING_CMD_MAGIC 0x50523131u
typedef enum { PROGRAMMING_CMD_CREATE=1, PROGRAMMING_CMD_ADD_LINE=2, PROGRAMMING_CMD_SET_VARIABLE=3, PROGRAMMING_CMD_QUERY_VARIABLE=4, PROGRAMMING_CMD_STOP=5 } ProgrammingCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t language; int32_t index; char name[32]; char text[64]; char type[16]; float value; } ProgrammingCmdMsg;
/* Tranche 7: MSG_REQUEST create/add-line/set/query variable/stop. No compile/run claim. */
int programming_handle_message(const Message* msg);

ProgrammingState* programming_module_state(void);
Module* programming_module(void);

#endif
