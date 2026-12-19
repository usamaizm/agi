#ifndef PATH_HINT_H
#define PATH_HINT_H

#include "module.h"
#include "port.h"
#include <limits.h>
#include <stdint.h>

#ifdef __GNUC__
#define HOT_PATH __attribute__((hot))
#define COLD_PATH __attribute__((cold))
#define ALWAYS_INLINE inline
#define NO_INLINE __attribute__((noinline))
#else
#define HOT_PATH
#define COLD_PATH
#define ALWAYS_INLINE
#define NO_INLINE
#endif

typedef struct {
    int hot_calls;
    int cold_calls;
    int inline_calls;
    int noinline_calls;
    /* Last reported value; 0 while all counts are 0. */
    int last_value;
} PathHintState;

void path_hint_init(void* state);
void path_hint_run(void* state);
void path_hint_cleanup(void* state);

/* (x+1)^2, saturated at INT_MAX. Pure; counts
 * nothing. */
HOT_PATH int path_hot_compute(int x);
/* Reports msg on stderr (NULL prints nothing) and
 * returns -1. Counts nothing. */
COLD_PATH int path_cold_error(const char* msg);
/* a + b, saturated at INT_MAX/INT_MIN. Pure. */
static ALWAYS_INLINE int path_inline_add(int a, int b) {
    if (b > 0 && a > INT_MAX - b) return INT_MAX;
    if (b < 0 && a < INT_MIN - b) return INT_MIN;
    return a + b;
}
/* Sum 0..x-1 (0 for x <= 0), saturated at INT_MAX.
 * Pure; counts nothing. */
NO_INLINE int path_noinline_slow(int x);

/* Binary MSG_NOTIFY payload for
 * path_hint_handle_message: producer-reported call
 * totals, recorded exactly; no path is taken by
 * message. Counts are >= 0; last_value is 0 while all
 * counts are 0. */
typedef struct {
    int32_t hot_calls;      /* >= 0, as reported */
    int32_t cold_calls;     /* >= 0, as reported */
    int32_t inline_calls;   /* >= 0, as reported */
    int32_t noinline_calls; /* >= 0, as reported */
    int32_t last_value;     /* as reported */
} PathHintReportMsg;

/* Real handler (dummy-handler tranche 29): MSG_NOTIFY
 * PathHintReportMsg records the producer-reported
 * state exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int path_hint_handle_message(const Message* msg);

PathHintState* path_hint_module_state(void);
Module* path_hint_module(void);

#endif
