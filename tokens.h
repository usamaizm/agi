#ifndef TOKENS_H
#define TOKENS_H

#include "module.h"
#include "port.h"
#include "token.h"

#ifndef MAX_TOKENS
#define MAX_TOKENS 128
#endif

typedef struct {
    Token tokens[MAX_TOKENS];
    int count;
    int total_processed;
    int max_capacity;
} TokensState;

void tokens_init(void* state);
void tokens_run(void* state);
void tokens_cleanup(void* state);

/* Appends exactly: empty or over-long text (never truncated
 * into a collision) and a negative type reject (-1) with
 * state untouched. Position and weight are not parameters,
 * so they record as unreported (0) instead of being
 * invented. Returns the new token's index. */
int tokens_add(TokensState* ts, const char* text, int type);
int tokens_count(TokensState* ts);
Token* tokens_get(TokensState* ts, int index);
int tokens_find(TokensState* ts, const char* text);
/* Empties the table; total_processed is cumulative and
 * stays exact across clears. */
void tokens_clear(TokensState* ts);

/* Real handler (dummy-handler tranche 26): MSG_NOTIFY
 * TokenReportMsg appends the producer-reported token
 * exactly (an empty report rejects); an exact duplicate
 * descriptor and a full table reject instead of silently
 * double-counting. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int tokens_handle_message(const Message* msg);

TokensState* tokens_module_state(void);
Module* tokens_module(void);

#endif
