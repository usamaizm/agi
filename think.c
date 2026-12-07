#include "think.h"
#include "cognition.h"
#include "reasoning.h"
#include "thinking.h"
#include "knowledge.h"
#include "brain.h"
#include "speech.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static ThinkState think_state = {0};
static Module think_mod;

void think_init(void* state) {
    ThinkState* t = (ThinkState*)state;
    if (!t) return;
    t->result_count = 0;
    t->processing = false;
    t->depth = 0;
    t->focus_level = 0.5f;
}

static void run_cognition_pipeline(ThinkState* t, const char* input) {
    (void)t;
    ReasoningState* reason = reasoning_module_state();
    KnowledgeState* know = knowledge_module_state();
    BrainState* brain = brain_module_state();
    Cognition* cognition = cognition_module_state();
    if (!cognition) return;

    cognition_perceive(cognition, input);
    cognition_cycle(cognition);

    if (reason) {
        reasoning_run(reason);
    }
    if (know) {
        knowledge_run(know);
    }
    if (brain) {
        brain->global_activity += 0.1f;
        if (brain->global_activity > 1.0f) brain->global_activity = 1.0f;
    }
}

int think_process(ThinkState* t, const char* input, char* output, int output_size) {
    if (!t || !input || !output || output_size <= 0) return -1;
    if (t->result_count >= MAX_THINK_RESULTS) return -1;

    ThinkResult* r = &t->results[t->result_count];
    strncpy(r->input, input, THINK_INPUT_SIZE - 1);
    r->input[THINK_INPUT_SIZE - 1] = '\0';
    r->timestamp = time(NULL);
    r->steps = 0;
    r->confidence = 0.0f;
    r->complete = true;

    t->processing = true;
    t->depth++;

    run_cognition_pipeline(t, input);

    Cognition* cognition = cognition_module_state();
    if (!cognition) {
        t->processing = false;
        return -1;
    }
    const char* prediction = cognition_get_prediction(cognition);
    if (prediction) {
        strncpy(r->output, prediction, THINK_OUTPUT_SIZE - 1);
        r->output[THINK_OUTPUT_SIZE - 1] = '\0';
        r->confidence = 0.7f;
    }

    if (r->output[0] == '\0') {
        snprintf(r->output, THINK_OUTPUT_SIZE - 1, "thinking about: %s", input);
        r->confidence = 0.3f;
    }

    ThinkingState* ts = thinking_module_state();
    if (ts) {
        thinking_add(ts, r->output, 0);
    }

    strncpy(output, r->output, output_size - 1);
    output[output_size - 1] = '\0';

    t->result_count++;
    t->processing = false;
    return 0;
}

bool think_is_busy(ThinkState* t) {
    return t && t->processing;
}

void think_clear(ThinkState* t) {
    if (t) {
        t->result_count = 0;
        t->processing = false;
    }
}

void think_run(void* state) {
    /* Thinking is requested through think_process; do not synthesize focus. */
    (void)state;
}

void think_cleanup(void* state) {
    (void)state;
    printf("[Think] Processed %d thoughts\n", think_state.result_count);
}

ThinkState* think_module_state(void) {
    return &think_state;
}

Module* think_module(void) {
    module_create(&think_mod, "think", &think_state, think_init, think_run, think_cleanup);
    return &think_mod;
}
