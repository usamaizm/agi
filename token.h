#ifndef TOKEN_H
#define TOKEN_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define MAX_TOKEN_TEXT 64

typedef struct {
    char text[MAX_TOKEN_TEXT];
    int type;
    int position;
    float weight;
} Token;

typedef struct {
    Token t;
    int token_id;
    int usage_count;
} TokenState;

void token_init(void* state);
void token_run(void* state);
void token_cleanup(void* state);

/* Records exactly: empty or over-long text (never truncated
 * into a collision) and a negative type reject (-1) with
 * state untouched. Position and weight are not parameters,
 * so they record as unreported (0) instead of being
 * invented; setting a token is not a use, so usage_count
 * is untouched. Returns the new token_id. */
int token_set(TokenState* ts, const char* text, int type);
Token* token_get(TokenState* ts);
int token_usage(TokenState* ts);

/* Binary MSG_NOTIFY payload for token_handle_message and
 * tokens_handle_message: one producer-reported token
 * descriptor, recorded exactly; nothing is tokenized by
 * message. An empty report (token_id 0) carries nothing. */
typedef struct {
    char text[MAX_TOKEN_TEXT]; /* nonempty when reported, zero-padded */
    int32_t type;              /* >= 0, as reported */
    int32_t position;          /* >= 0, 0 = unreported */
    float weight;              /* finite, >= 0, as reported */
    int32_t token_id;          /* >= 0; 0 = empty report */
    int32_t usage_count;       /* >= 0, as reported */
} TokenReportMsg;

/* Real handler (dummy-handler tranche 26): MSG_NOTIFY
 * TokenReportMsg records the producer-reported descriptor
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int token_handle_message(const Message* msg);

TokenState* token_module_state(void);
Module* token_module(void);

#endif
