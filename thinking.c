#include "thinking.h"
#include "knowledge.h"
#include "reasoning.h"
#include "brain.h"
#include "speech.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static ThinkingState thinking_state = {0};
static int thinking_last_spoken = 0;

void thinking_init(void* state) {
    ThinkingState* t = (ThinkingState*)state;
    t->thought_count = 0;
    t->current_depth = 0.5f;
    t->thinking_mode = 0;
    t->last_think_time = time(NULL);

    thinking_add(t, "I exist", 3);
    thinking_add(t, "I can learn", 0);
}

int thinking_add(ThinkingState* t, const char* thought, int category) {
    if (!t || !thought || t->thought_count >= MAX_THOUGHTS) return -1;

    if (category < 0) category = 0;
    if (category > 3) category = 3;

    strncpy(t->thoughts[t->thought_count].thought, thought, 127);
    t->thoughts[t->thought_count].thought[127] = '\0';
    t->thoughts[t->thought_count].depth = t->current_depth;
    t->thoughts[t->thought_count].category = category;
    t->thoughts[t->thought_count].timestamp = time(NULL);
    t->thoughts[t->thought_count].iterations = 1;

    t->thought_count++;
    return t->thought_count - 1;
}

int thinking_analyze(ThinkingState* t) {
    if (!t || t->thought_count == 0) return -1;

    int category_counts[4] = {0};
    float total_depth = 0.0f;

    for (int i = 0; i < t->thought_count; i++) {
        category_counts[t->thoughts[i].category]++;
        total_depth += t->thoughts[i].depth;
    }

    t->current_depth = total_depth / t->thought_count;

    
    int max_count = 0;
    t->thinking_mode = 0;
    for (int i = 0; i < 4; i++) {
        if (category_counts[i] > max_count) {
            max_count = category_counts[i];
            t->thinking_mode = i;
        }
    }

    return t->thinking_mode;
}

void thinking_set_mode(ThinkingState* t, int mode) {
    if (!t || mode < 0 || mode > 3) return;
    t->thinking_mode = mode;
}

void thinking_run(void* state) {
    ThinkingState* t = (ThinkingState*)state;
    SystemContext* ctx = agi_context();
    if (!t || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    ReasoningState* r = reasoning_module_state();
    BrainState* b = brain_module_state();

    
    if (b && b->global_activity > 0.6f && rand() % 100 < 15) {
        const char* thought_types[] = {
            "analyzing_patterns",
            "considering_implications",
            "reflecting_on_experience",
            "generating_ideas",
            "evaluating_evidence"
        };
        int cat = rand() % 4;
        thinking_add(t, thought_types[cat], cat);
    }

    
    if (r && r->conclusion_count > 2) {
        t->current_depth = 0.8f;
    }

    
    thinking_analyze(t);
    
    if (t->thought_count > thinking_last_spoken && t->thought_count > 0) {
        const char* latest = t->thoughts[t->thought_count - 1].thought;
        if (latest && latest[0] != '\0') {
            speech_say_text(latest);
            thinking_last_spoken = t->thought_count;
        }
    }

    
    if (t->thought_count > 5) {
        emit_action(ctx, 1, 0.2f, 31);
    }
}

void thinking_cleanup(void* state) {
    ThinkingState* t = (ThinkingState*)state;
    if (t) {
        printf("[Thinking] Thoughts: %d, Depth: %.2f, Mode: %d\n", 
               t->thought_count, t->current_depth, t->thinking_mode);
    }
}

ThinkingState* thinking_module_state(void) {
    return &thinking_state;
}

Module* thinking_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "thinking", &thinking_state, thinking_init, thinking_run, thinking_cleanup);
    }
    return &m;
}
