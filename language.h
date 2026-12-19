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
#include "port.h"
#include <stddef.h>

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

/* Taught-rule lookup (Milestone C, Stage D; design §2.1; owner decision
 * 2026-12-10: teach: writes PROPOSED only): canonical first, legacy
 * fallback. A taught assertion for the exact input wins — ACCEPTED
 * before PROPOSED, so a promoted fact outranks a merely proposed one
 * (case-sensitive, like the canonical store); otherwise the legacy
 * knowledge.dat list is scanned case-insensitively, first match wins
 * — except a rule whose canonical twin is RETRACTED is skipped, so a
 * retraction is never resurrected by the legacy export. A PROPOSED
 * taught fact is usable as a rule here; it is not accepted evidence
 * for the reasoning consult, which counts ACCEPTED assertions only.
 * Returns 1 with the result in output, else 0. */
int language_taught_rule_lookup(const char* input, char* output, size_t output_size);

/* Real handler (dummy-handler tranche 7): MSG_NOTIFY text payload
 * (nonempty, NUL-terminated, <= MAX_MESSAGE_SIZE) is tokenized
 * only. No response is generated, no model consulted, nothing
 * spoken. Any other type/payload is rejected (-1), state
 * untouched. */
int language_handle_message(const Message* msg);

LanguageState* language_module_state(void);
Module* language_module(void);

#endif
