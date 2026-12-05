#ifndef SEMANTICS_H
#define SEMANTICS_H

#include "semantic.h"

#define MAX_DISCOURSE 8
#define MAX_MEANING_LEN 512

typedef struct {
    char topic[MAX_TERM_LEN];
    char focus[MAX_TERM_LEN];
    utterance_intent last_intent;
    char history[MAX_DISCOURSE][MAX_MEANING_LEN];
    int history_count;
    float curiosity;
    float engagement;
} discourse_state;

void semantics_init(void);
discourse_state* semantics_state(void);
void semantics_process(const semantic_analysis* analysis, char* meaning, int meaning_size);
void semantics_resolve_context(semantic_analysis* analysis);
void semantics_generate_response(const char* input, char* output, int output_size);

#endif
