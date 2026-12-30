#include "language.h"
#include "io.h"
#include "knowledge.h"
#include "knowledge_graph.h"
#include "model_provider.h"
#include "semantic_web.h"
#include "semantic.h"
#include "semantics.h"
#include "memory_safety.h"
#include "speech.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

#define CONTEXT_SIZE 5
#define TOPIC_SIZE 64

typedef struct {
    char text[256];
    char response[256];
} ConversationEntry;

typedef struct {
    char topic[TOPIC_SIZE];
    int turn_count;
} ConversationContext;

static ConversationEntry conversation[CONTEXT_SIZE];
static int conversation_index = 0;
static int conversation_count = 0;
static ConversationContext ctx = {0};



static void language_build_conversation_context(char* output, size_t output_size) {
    if (!output || output_size == 0) return;
    output[0] = '\0';

    int first = (conversation_index - conversation_count + CONTEXT_SIZE) % CONTEXT_SIZE;
    for (int i = 0; i < conversation_count; ++i) {
        int index = (first + i) % CONTEXT_SIZE;
        size_t used = strlen(output);
        if (used >= output_size - 1) break;
        safe_snprintf(output + used, output_size - used,
                      "User: %s\nAssistant: %s\n",
                      conversation[index].text, conversation[index].response);
    }
}

static int language_equal_ignoring_case(const char* left, const char* right) {
    if (!left || !right) return 0;
    while (*left && *right) {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) return 0;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

int language_taught_rule_lookup(const char* input, char* output, size_t output_size) {
    KnowledgeState* knowledge = knowledge_module_state();
    if (!knowledge || !input || !output || output_size == 0) return 0;

    /* Canonical first: a taught assertion wins. ACCEPTED is tried
     * before PROPOSED, so a promoted fact outranks a merely proposed
     * one. teach: writes PROPOSED only (owner decision 2026-12-10),
     * so the PROPOSED query is what makes a taught rule usable as a
     * rule at all; the reasoning consult is a separate path and still
     * counts ACCEPTED assertions only, so a taught fact is not
     * accepted evidence until promoted. Exact, case-sensitive match —
     * the canonical store is case-sensitive; the legacy list below is
     * the case-insensitive fallback. */
    Assertion found[8];
    if (kg_assert_query_all(input, "taught", NULL, ASSERT_ACCEPTED,
                            found, 8) > 0) {
        safe_strcpy(output, found[0].object, output_size);
        return 1;
    }
    if (kg_assert_query_all(input, "taught", NULL, ASSERT_PROPOSED,
                            found, 8) > 0) {
        safe_strcpy(output, found[0].object, output_size);
        return 1;
    }

    for (int i = 0; i < knowledge->fact_count && i < MAX_FACTS; ++i) {
        char condition[128] = {0};
        char result[128] = {0};
        if (!knowledge_split_rule(knowledge->facts[i], condition,
                                  sizeof(condition), result,
                                  sizeof(result))) continue;

        if (language_equal_ignoring_case(input, condition)) {
            /* A canonical RETRACTED twin suppresses the legacy rule:
             * the maintainer retracted it; the legacy list is only
             * an export and must not resurrect it. */
            Assertion retracted[4];
            if (kg_assert_query_all(condition, "taught", result,
                                    ASSERT_RETRACTED, retracted, 4) > 0) {
                continue;
            }
            safe_strcpy(output, result, output_size);
            return 1;
        }
    }
    return 0;
}

static void add_to_conversation(const char* input, const char* response) {
    safe_strcpy(conversation[conversation_index].text, input, sizeof(conversation[conversation_index].text));
    safe_strcpy(conversation[conversation_index].response, response, sizeof(conversation[conversation_index].response));
    conversation_index = (conversation_index + 1) % CONTEXT_SIZE;
    if (conversation_count < CONTEXT_SIZE) conversation_count++;
}

static int was_response_used(const char* response) {
    for (int i = 0; i < conversation_count; i++) {
        if (strcmp(conversation[i].response, response) == 0) return 1;
    }
    return 0;
}

static void update_context(const char* response) {
    ctx.turn_count++;
    char* topic_words[] = {"about ", "regarding ", "concerning ", "on "};
    for (int i = 0; i < 4; i++) {
        char* p = strstr(response, topic_words[i]);
        if (p) {
            p += strlen(topic_words[i]);
            int len = (int)strlen(p);
            if (len > TOPIC_SIZE - 1) len = TOPIC_SIZE - 1;
            memcpy(ctx.topic, p, (size_t)len);
            ctx.topic[len] = '\0';
            char* end = strchr(ctx.topic, ' ');
            if (end) *end = '\0';
            end = strchr(ctx.topic, '.');
            if (end) *end = '\0';
            end = strchr(ctx.topic, '?');
            if (end) *end = '\0';
            break;
        }
    }
}

void language_init(void* state) {
    LanguageState* lang = (LanguageState*)state;
    lang->token_count = 0;
    lang->sentence[0] = '\0';
    conversation_index = 0;
    conversation_count = 0;
    ctx.turn_count = 0;
    ctx.topic[0] = '\0';
    srand((unsigned int)time(NULL));
    AGI_REPORT(semantic_web_init(), "language_init: loading semantic web");
    semantic_init();
    semantics_init();
}

void language_run(void* state) {
    LanguageState* lang = (LanguageState*)state;
    IOState* io = io_module_state();
    if (!io || !io->input_ready) return;

    language_tokenize(lang, io->input);
    io->input_ready = 0;

    const char* input = io->input;
    char response[512] = {0};
    if (language_taught_rule_lookup(input, response, sizeof(response))) {
        update_context(response);
        add_to_conversation(input, response);
        io_write(io, response);
        speech_say_text(response);
        return;
    }

    char provider_context[2048] = {0};
    language_build_conversation_context(provider_context, sizeof(provider_context));
    if (agi_model_generate(provider_context, input, response, sizeof(response)) == 1) {
        update_context(response);
        add_to_conversation(input, response);
        io_write(io, response);
        speech_say_text(response);
        return;
    }

    semantic_analysis analysis;
    semantic_analyze(input, &analysis);
    semantics_resolve_context(&analysis);
    semantic_feed_web(&analysis);
    semantic_web_learn_from_input(input);

    int used_web = semantic_web_generate(input, response, sizeof(response));
    if (used_web && !was_response_used(response)) {
        update_context(response);
        add_to_conversation(input, response);
        io_write(io, response);
        speech_say_text(response);
        return;
    }

    char meaning[MAX_MEANING_LEN] = {0};
    semantics_process(&analysis, meaning, sizeof(meaning));
    if (meaning[0] && !was_response_used(meaning)) {
        safe_strcpy(response, meaning, sizeof(response));
        update_context(response);
        add_to_conversation(input, response);
        io_write(io, response);
        speech_say_text(response);
        return;
    }

    char known[256] = {0};
    for (int i = semantic_web_node_count() - 1; i >= 0; i--) {
        const web_node* wn = semantic_web_node(i);
        if (wn && wn->familiarity > 0.3f) {
            safe_snprintf(known, sizeof(known), "Tell me more about %s.", wn->word);
            if (!was_response_used(known)) break;
            known[0] = '\0';
        }
    }
    if (known[0]) {
        safe_strcpy(response, known, sizeof(response));
    } else {
        safe_strcpy(response, "Teach me something new.", sizeof(response));
    }

    update_context(response);
    add_to_conversation(input, response);
    io_write(io, response);
    speech_say_text(response);
}

void language_cleanup(void* state) {
    (void)state;
    AGI_REPORT(semantic_web_save(), "language_cleanup: saving semantic web");
}

void language_tokenize(LanguageState* lang, const char* text) {
    if (!lang || !text) return;
    lang->token_count = 0;
    char copy[512] = {0};
    safe_strcpy(copy, text, sizeof(copy));
    char* token = strtok(copy, " \t\n");
    while (token && lang->token_count < MAX_TOKENS) {
        safe_strcpy(lang->tokens[lang->token_count], token, sizeof(lang->tokens[lang->token_count]));
        lang->token_count++;
        token = strtok(NULL, " \t\n");
    }
}

const char* language_generate(LanguageState* lang) {
    if (!lang || lang->token_count == 0) return NULL;
    lang->sentence[0] = '\0';
    for (int i = 0; i < lang->token_count && i < 10; i++) {
        size_t sentence_len = strnlen(lang->sentence, MAX_SENTENCE_LEN);
        size_t token_len = strnlen(lang->tokens[i],
                                   sizeof(lang->tokens[i]));
        if (sentence_len >= MAX_SENTENCE_LEN ||
            token_len >= sizeof(lang->tokens[i]) ||
            sentence_len + token_len + 2 > MAX_SENTENCE_LEN) break;
        if (i > 0) safe_strcat(lang->sentence, " ",
                               sizeof(lang->sentence));
        safe_strcat(lang->sentence, lang->tokens[i],
                    sizeof(lang->sentence));
    }
    return lang->sentence;
}

static LanguageState state = {0};

LanguageState* language_module_state(void) {
    return &state;
}

Module* language_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "language", &state, language_init, language_run, language_cleanup);
    }
    return &m;
}

/* Shared text-payload contract (episodic_memory pattern): nonempty,
 * NUL-terminated, no interior NUL, bounded by the destination. */
static int language_text_payload(const Message* msg, size_t max) {
    return msg && msg->size >= 2 && msg->size <= max &&
           msg->data[msg->size - 1] == '\0' &&
           memchr(msg->data, '\0', msg->size) == msg->data + msg->size - 1;
}

int language_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        !language_text_payload(msg, MAX_MESSAGE_SIZE)) {
        return -1;
    }
    int has_token = 0;
    for (size_t i = 0; i + 1 < msg->size; i++) {
        if (msg->data[i] != ' ' && msg->data[i] != '\t' &&
            msg->data[i] != '\n') {
            has_token = 1;
            break;
        }
    }
    if (!has_token) return -1;
    /* Tokenize only: no generation, model, or speech path. */
    language_tokenize(&state, msg->data);
    return 0;
}
