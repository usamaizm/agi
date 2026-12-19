#ifndef COMPILING_H
#define COMPILING_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int current_stage;  /* 0 = idle, else 1..total_stages */
    int stage_progress; /* 0..100, as reported */
    int total_stages;   /* 0 = unreported */
    long started_at;    /* 0 = unreported */
    int error_halt;     /* exactly 0/1 */
} CompilingState;

void compiling_init(void* state);
void compiling_run(void* state);
void compiling_cleanup(void* state);

/* Explicit begin: only with a reported stage total;
 * stamps the real current time. With no total reported
 * it is refused instead of inventing one. */
void compiling_begin(CompilingState* cs);
/* Explicit advance: only from a begun, unhalted stage
 * before the last; ticking never advances. */
void compiling_advance(CompilingState* cs);
/* Stage name for the known six-stage pipeline; "idle"
 * before begin, "complete" at the reported total, and
 * "unknown" for anything unreported or inconsistent. */
const char* compiling_get_stage_name(CompilingState* cs);

/* Binary MSG_NOTIFY payload for compiling_handle_message:
 * one producer-reported compiling descriptor, recorded
 * exactly; no stage is begun or advanced by message. */
typedef struct {
    int32_t current_stage;  /* 0..total_stages */
    int32_t stage_progress; /* 0..100 */
    int32_t total_stages;   /* >= 0; 0 = unreported */
    int32_t error_halt;     /* exactly 0/1 */
    int64_t started_at;     /* >= 0; 0 = unreported */
} CompilingReportMsg;

/* Real handler (dummy-handler tranche 25): MSG_NOTIFY
 * CompilingReportMsg records the producer-reported
 * descriptor exactly and advances nothing. Unknown types
 * and malformed payloads reject (-1) with state untouched. */
int compiling_handle_message(const Message* msg);

CompilingState* compiling_module_state(void);
Module* compiling_module(void);

#endif
