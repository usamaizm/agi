#ifndef COMPILE_H
#define COMPILE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    char source_text[512];
    int compiled;
    long compile_time_ms;
    int error_count;
    char error_msg[128];
    int output_size;
} CompileState;

void compile_init(void* state);
void compile_run(void* state);
void compile_cleanup(void* state);

/* Records source exactly; over-long source is a no-op,
 * never truncated. Feeding resets compiled, errors,
 * output size, and compile time instead of carrying a
 * stale result onto new source. */
void compile_feed(CompileState* cs, const char* source);
/* No compiler exists: execution is refused and state is
 * left untouched, instead of fabricating compiled=1 and
 * an invented output size. */
void compile_execute(CompileState* cs);
/* No output exists to return: writes the empty string,
 * never passing the source off as compiled output. */
void compile_get_output(CompileState* cs, char* out, int max);
void compile_reset(CompileState* cs);

/* Binary MSG_NOTIFY payload for compile_handle_message:
 * one producer-reported compile descriptor, recorded
 * exactly; compilation is the producer's assertion only.
 * Text fields are bounded so the payload fits
 * MAX_MESSAGE_SIZE; longer source remains recordable via
 * compile_feed. */
typedef struct {
    char source_text[128];     /* may be empty, zero-padded */
    char error_msg[64];        /* may be empty, zero-padded */
    int32_t compiled;          /* exactly 0/1 */
    int32_t error_count;       /* >= 0, as reported */
    int32_t output_size;       /* >= 0, as reported */
    int64_t compile_time_ms;   /* >= 0, as reported */
} CompileReportMsg;

/* Real handler (dummy-handler tranche 25): MSG_NOTIFY
 * CompileReportMsg records the producer-reported
 * descriptor exactly and compiles nothing. Unknown types
 * and malformed payloads reject (-1) with state untouched. */
int compile_handle_message(const Message* msg);

CompileState* compile_module_state(void);
Module* compile_module(void);

#endif
