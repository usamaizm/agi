#ifndef WEAK_H
#define WEAK_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#ifdef __GNUC__
#define WEAK __attribute__((weak))
#else
#define WEAK
#endif

typedef struct {
    /* Explicit weak_install calls recorded. */
    int override_count;
    /* Explicit weak_call_default calls recorded. */
    int default_count;
    /* Last installed symbol; empty while override_count
     * is 0. */
    char last_symbol[64];
} WeakState;

#ifdef __GNUC__
/* Weak default: returns -1, handling nothing, until a
 * strong definition overrides it at link time. */
int WEAK weak_default_handler(const char* msg);
/* Record an installed override symbol exactly. A NULL
 * state/symbol, an empty symbol, or one that does not
 * fit whole leaves state untouched. */
void weak_install(WeakState* ws, const char* symbol);
/* Call the (possibly overridden) default handler and
 * count the default call only; a -1 result invents no
 * override. */
int weak_call_default(WeakState* ws, const char* msg);
/* Default-call count, or -1 for NULL/corrupt state. */
int weak_get_count(WeakState* ws);
#endif

void weak_init(void* state);
void weak_run(void* state);
void weak_cleanup(void* state);

/* Binary MSG_NOTIFY payload for weak_handle_message:
 * producer-reported weak-symbol totals, recorded
 * exactly; nothing is installed or called by message.
 * Counts are >= 0; last_symbol is nonempty zero-padded
 * text exactly while override_count is positive. */
typedef struct {
    int32_t override_count; /* >= 0, as reported */
    int32_t default_count;  /* >= 0, as reported */
    char last_symbol[64];   /* zero-padded */
} WeakReportMsg;

/* Real handler (dummy-handler tranche 29): MSG_NOTIFY
 * WeakReportMsg records the producer-reported state
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int weak_handle_message(const Message* msg);

WeakState* weak_module_state(void);
Module* weak_module(void);

#endif
