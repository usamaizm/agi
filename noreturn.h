#ifndef NORETURN_H
#define NORETURN_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef _MSC_VER
#define NORETURN_ATTR __declspec(noreturn)
#else
#define NORETURN_ATTR _Noreturn
#endif

#define NORETURN_REASON_MAX 64

typedef struct {
    int called_count;
    char last_reason[NORETURN_REASON_MAX];
} NoreturnState;

void noreturn_init(void* state);
void noreturn_run(void* state);
void noreturn_cleanup(void* state);

NORETURN_ATTR void noreturn_abort(const char* reason);
NORETURN_ATTR void noreturn_shutdown(const char* reason);
NORETURN_ATTR void noreturn_panic(const char* file, int line, const char* msg);
/* Records the reason exactly when it fits (never
 * truncated into a collision), then aborts. A NULL or
 * over-long reason is reported as unreported, not
 * invented. */
void noreturn_fatal(NoreturnState* ns, const char* msg);

/* Binary MSG_NOTIFY payload for noreturn_handle_message:
 * one producer-reported fatal-call record. Recording it
 * aborts, shuts down, and panics nothing. */
typedef struct {
    char last_reason[NORETURN_REASON_MAX]; /* zero-padded;
        nonempty exactly when called_count > 0 */
    int32_t called_count; /* >= 0, as reported */
} NoreturnReportMsg;

/* Real handler (dummy-handler tranche 27): MSG_NOTIFY
 * NoreturnReportMsg records the producer-reported record
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int noreturn_handle_message(const Message* msg);

NoreturnState* noreturn_module_state(void);
Module* noreturn_module(void);

#endif
