#ifndef LANGUAGE_H
#define LANGUAGE_H

/*
 * language.h — tokenizer and sentence generator.
 *
 * Splits input into at most 128 tokens and generates from a
 * 256-byte sentence buffer. Part of the running core listed in
 * AGENTS.md; an experimental module, not a general language core.
 */

#include "module.h"

#ifndef MAX_TOKENS
#define MAX_TOKENS 128
#endif
#define MAX_SENTENCE_LEN 256

typedef struct {
    char tokens[MAX_TOKENS][32];
    int token_count;
    char sentence[MAX_SENTENCE_LEN];
} LanguageState;

void language_init(void* state);
void language_run(void* state);
void language_cleanup(void* state);

void language_tokenize(LanguageState* lang, const char* text);
const char* language_generate(LanguageState* lang);

LanguageState* language_module_state(void);
Module* language_module(void);

#endif
