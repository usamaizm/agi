#ifndef TOKEN_PASTE_H
#define TOKEN_PASTE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define STRINGIFY(x) #x
#define TOKEN_PASTE(a, b) a ## b

#define MAKE_VAR(name) TOKEN_PASTE(var_, name)
#define MAKE_FN(name) TOKEN_PASTE(fn_, name)

typedef struct {
    int paste_count;
    int stringify_count;
    char last_stringified[128];
    int expanded_value;
} TokenPasteState;

void token_paste_init(void* state);
void token_paste_run(void* state);
void token_paste_cleanup(void* state);

/* The decimal text of x exactly (not the literal name of
 * the parameter). Counts nothing. */
const char* token_paste_stringify(int x);
/* Exact sum, saturating at INT_MAX/INT_MIN instead of
 * overflowing. */
int token_paste_combine(int a, int b);
/* -1 on NULL instead of inventing a count. */
int token_paste_count(TokenPasteState* ts);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is pasted or stringified by
 * message. Counts >= 0, last_stringified is zero-padded
 * and nonempty exactly while stringify_count > 0, and
 * with nothing pasted or stringified expanded_value
 * is 0. */
typedef struct {
    int32_t paste_count;
    int32_t stringify_count;
    int32_t expanded_value;
    char last_stringified[128];
} TokenPasteReportMsg;

/* Real handler (dummy-handler tranche 34): MSG_NOTIFY
 * TokenPasteReportMsg records the producer-reported
 * totals exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int token_paste_handle_message(const Message* msg);

TokenPasteState* token_paste_module_state(void);
Module* token_paste_module(void);

#endif
