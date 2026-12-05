#include "semantics.h"
#include "semantic_web.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <math.h>

static discourse_state disc = {0};

void semantics_init(void) {
    disc.topic[0] = '\0';
    disc.focus[0] = '\0';
    disc.last_intent = intent_unknown;
    disc.history_count = 0;
    disc.curiosity = 0.5f;
    disc.engagement = 0.5f;
    srand((unsigned int)time(NULL));
}

discourse_state* semantics_state(void) {
    return &disc;
}

void semantics_resolve_context(semantic_analysis* analysis) {
    if (!analysis) return;

    if (analysis->focus[0] == '\0' && disc.focus[0] != '\0') {
        safe_strcpy(analysis->focus, disc.focus, sizeof(analysis->focus));
    }
    if (analysis->topic[0] == '\0' && disc.topic[0] != '\0') {
        safe_strcpy(analysis->topic, disc.topic, sizeof(analysis->topic));
    }

    for (int w = 0; w < analysis->word_count; w++) {
        if (strcmp(analysis->words[w], "it") == 0 || strcmp(analysis->words[w], "this") == 0 ||
            strcmp(analysis->words[w], "that") == 0 || strcmp(analysis->words[w], "they") == 0) {
            if (disc.focus[0] != '\0') {
                safe_strcpy(analysis->words[w], disc.focus, MAX_TERM_LEN);
                if (analysis->focus[0] == '\0') {
                    safe_strcpy(analysis->focus, disc.focus, sizeof(analysis->focus));
                }
            }
        }
    }
}

static void lower_str(char* s) {
    if (!s) return;
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

void semantics_process(const semantic_analysis* analysis, char* meaning, int meaning_size) {
    if (!analysis || !meaning) return;
    meaning[0] = '\0';

    if (analysis->focus[0]) {
        safe_strcpy(disc.focus, analysis->focus, sizeof(disc.focus));
    }
    if (analysis->topic[0]) {
        safe_strcpy(disc.topic, analysis->topic, sizeof(disc.topic));
    }
    disc.last_intent = analysis->intent;

    if (analysis->intent == intent_teaching) {
        disc.curiosity = fminf(1.0f, disc.curiosity + 0.1f);
        disc.engagement = fminf(1.0f, disc.engagement + 0.1f);
    } else if (analysis->intent == intent_question) {
        disc.curiosity = fminf(1.0f, disc.curiosity + 0.05f);
    }

    if (analysis->triple_count > 0) {
        char buf[MAX_MEANING_LEN] = {0};
        for (int t = 0; t < analysis->triple_count && t < 3; t++) {
            char part[128] = {0};
            safe_snprintf(part, sizeof(part), "%s %s %s",
                          analysis->triples[t].subject,
                          analysis->triples[t].predicate,
                          analysis->triples[t].object);
            if (t > 0) safe_strcat(buf, "; ", sizeof(buf) - strlen(buf) - 1);
            safe_strcat(buf, part, sizeof(buf) - strlen(buf) - 1);
        }
        safe_snprintf(meaning, (size_t)meaning_size, "I understand: %s.", buf);
    } else if (analysis->intent == intent_greeting) {
        safe_strcpy(meaning, "Hello! I am ready to learn.", (size_t)meaning_size);
    } else if (analysis->intent == intent_question) {
        if (analysis->focus[0]) {
            safe_snprintf(meaning, (size_t)meaning_size, "I want to understand %s.", analysis->focus);
        } else {
            safe_strcpy(meaning, "I want to learn more.", (size_t)meaning_size);
        }
    } else if (analysis->intent == intent_command) {
        if (analysis->focus[0]) {
            safe_snprintf(meaning, (size_t)meaning_size, "Teach me about %s.", analysis->focus);
        } else {
            safe_strcpy(meaning, "I am listening.", (size_t)meaning_size);
        }
    } else {
        if (analysis->word_count > 2 && analysis->focus[0]) {
            char related[64] = {0};
            int idx = semantic_web_find(analysis->focus);
            if (idx >= 0 && semantic_web_random_connected(idx, link_related, related, sizeof(related))) {
                safe_snprintf(meaning, (size_t)meaning_size,
                              "%s relates to %s.", analysis->focus, related);
            } else {
                safe_snprintf(meaning, (size_t)meaning_size,
                              "I hear you speak of %s.", analysis->focus);
            }
        } else if (disc.topic[0]) {
            safe_snprintf(meaning, (size_t)meaning_size,
                          "Tell me more about %s.", disc.topic);
        } else {
            safe_strcpy(meaning, "I am learning.", (size_t)meaning_size);
        }
    }

    if (disc.history_count < MAX_DISCOURSE) {
        safe_strcpy(disc.history[disc.history_count], meaning, MAX_MEANING_LEN);
        disc.history_count++;
    }
}

void semantics_generate_response(const char* input, char* output, int output_size) {
    if (!input || !output) return;
    output[0] = '\0';

    semantic_analysis analysis;
    semantic_analyze(input, &analysis);
    semantics_resolve_context(&analysis);
    semantic_feed_web(&analysis);

    char meaning[MAX_MEANING_LEN] = {0};
    semantics_process(&analysis, meaning, sizeof(meaning));

    if (meaning[0]) {
        safe_strcpy(output, meaning, (size_t)output_size);
    }
}
