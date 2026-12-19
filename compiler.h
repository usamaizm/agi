#ifndef COMPILER_H
#define COMPILER_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int optimization_level; /* -1 = unreported, else 0..3 */
    int pass_count;
    int passes_completed;
    int warnings;
    int errors;
    char target_format[32];    /* empty = unreported */
    char compiler_version[32]; /* empty = unreported */
} CompilerState;

void compiler_init(void* state);
void compiler_run(void* state);
void compiler_cleanup(void* state);

/* Exactly 0..3; anything else is a no-op, never clamped. */
void compiler_set_optimization(CompilerState* cs, int level);
/* No pass executor exists: running a pass is refused and
 * state is left untouched, instead of fabricating pass
 * completion, warnings, or errors. */
void compiler_run_pass(CompilerState* cs, int pass_id);
/* Exact percentage of reported passes completed, or -1
 * when no pass count is reported (never an invented 0). */
int compiler_get_progress(CompilerState* cs);

/* Binary MSG_NOTIFY payload for compiler_handle_message:
 * one producer-reported compiler descriptor, recorded
 * exactly; no pass is run by message. */
typedef struct {
    char target_format[32];    /* may be empty, zero-padded */
    char compiler_version[32]; /* may be empty, zero-padded */
    int32_t optimization_level; /* -1 = unreported, else 0..3 */
    int32_t pass_count;         /* >= 0, as reported */
    int32_t passes_completed;   /* 0..pass_count, as reported */
    int32_t warnings;           /* >= 0, as reported */
    int32_t errors;             /* >= 0, as reported */
} CompilerReportMsg;

/* Real handler (dummy-handler tranche 25): MSG_NOTIFY
 * CompilerReportMsg records the producer-reported
 * descriptor exactly and runs nothing. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int compiler_handle_message(const Message* msg);

CompilerState* compiler_module_state(void);
Module* compiler_module(void);

#endif
