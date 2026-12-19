#ifndef JUMP_H
#define JUMP_H

#include "module.h"
#include "port.h"
#include <setjmp.h>
#include <stdint.h>

typedef struct {
    jmp_buf recovery_point;
    int error_count;
    int recovery_count;
    int last_error_code;
    int has_recovery;
} JumpState;

void jump_init(void* state);
void jump_run(void* state);
void jump_cleanup(void* state);

/* A recovery point cannot be established by a callee for
 * its caller (setjmp must run in the recovering frame),
 * so this refuses (-1) instead of claiming a try block. */
int jump_try(JumpState* js);
/* Records the reported error exactly and jumps nowhere:
 * a reported recovery point is not a usable jmp_buf in
 * this process, so no longjmp is ever taken on it. A
 * zero code records nothing. */
void jump_throw(JumpState* js, int error_code);
/* -1 on NULL instead of inventing an empty count. */
int jump_error_count(JumpState* js);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is thrown or recovered by
 * message and the jmp_buf is never transferred. Counts
 * are >= 0, recoveries never exceed errors, the last
 * code is nonzero exactly while an error is reported,
 * and has_recovery is exactly 0/1. */
typedef struct {
    int32_t error_count;    /* >= recovery_count */
    int32_t recovery_count; /* >= 0 */
    int32_t last_error_code; /* nonzero iff error_count > 0 */
    int32_t has_recovery;   /* exactly 0/1 */
} JumpReportMsg;

/* Real handler (dummy-handler tranche 35): MSG_NOTIFY
 * JumpReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int jump_handle_message(const Message* msg);

JumpState* jump_module_state(void);
Module* jump_module(void);

#endif
