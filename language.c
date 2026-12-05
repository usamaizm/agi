#include "language.h"
#include "io.h"
#include "knowledge.h"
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

static int language_apply_taught_rule(const char* input, char* output, size_t output_size) {
    KnowledgeState* knowledge = knowledge_module_state();
    if (!knowledge || !input || !output || output_size == 0) return 0;

    for (int i = 0; i < knowledge->fact_count && i < MAX_FACTS; ++i) {
        const char* fact = knowledge->facts[i];
        const char* separator = strchr(fact, '=');
        if (!separator) continue;

        char condition[128] = {0};
        char result[128] = {0};
        size_t condition_length = (size_t)(separator - fact);
        if (condition_length >= sizeof(condition)) continue;
        memcpy(condition, fact, condition_length);
        condition[condition_length] = '\0';
        safe_strcpy(result, separator + 1, sizeof(result));

        char* condition_start = condition;
        while (*condition_start && isspace((unsigned char)*condition_start)) ++condition_start;
        char* condition_end = condition_start + strlen(condition_start);
        while (condition_end > condition_start && isspace((unsigned char)condition_end[-1])) {
            *--condition_end = '\0';
        }

        char* result_start = result;
        while (*result_start && isspace((unsigned char)*result_start)) ++result_start;
        char* result_end = result_start + strlen(result_start);
        while (result_end > result_start && isspace((unsigned char)result_end[-1])) {
            *--result_end = '\0';
        }

        if (*condition_start && *result_start &&
            language_equal_ignoring_case(input, condition_start)) {
            safe_strcpy(output, result_start, output_size);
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
    if (language_apply_taught_rule(input, response, sizeof(response))) {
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
        if (strlen(lang->sentence) + strlen(lang->tokens[i]) + 2 > MAX_SENTENCE_LEN) break;
        if (i > 0) strcat(lang->sentence, " ");
        strcat(lang->sentence, lang->tokens[i]);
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
