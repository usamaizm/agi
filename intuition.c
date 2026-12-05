#include "intuition.h"
#include "knowledge.h"
#include "reasoning.h"
#include "brain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static IntuitionState intuition_state = {0};

void intuition_init(void* state) {
    IntuitionState* i = (IntuitionState*)state;
    i->intuition_count = 0;
    i->trust_level = 0.5f;
    i->last_insight_time = time(NULL);
}

int intuition_receive(IntuitionState* i, const char* description, float confidence) {
    if (!i || !description || i->intuition_count >= MAX_INTUITION_ITEMS) return -1;

    strncpy(i->intuitions[i->intuition_count].description, description, 95);
    i->intuitions[i->intuition_count].description[95] = '\0';
    i->intuitions[i->intuition_count].confidence = confidence;
    i->intuitions[i->intuition_count].alignment = 0.5f;
    i->intuitions[i->intuition_count].timestamp = time(NULL);
    i->intuitions[i->intuition_count].source = -1;

    i->intuition_count++;
    return i->intuition_count - 1;
}

int intuition_evaluate(IntuitionState* i) {
    if (!i || i->intuition_count == 0) return 0;

    int high_confidence = 0;
    float total_alignment = 0.0f;

    for (int j = 0; j < i->intuition_count; j++) {
        if (i->intuitions[j].confidence > 0.7f) {
            high_confidence++;
        }
        total_alignment += i->intuitions[j].alignment;
    }

    
    i->trust_level = 0.8f * i->trust_level + 0.2f * ((float)high_confidence / i->intuition_count);

    return high_confidence;
}

float intuition_get_trust(IntuitionState* i) {
    return i ? i->trust_level : 0.0f;
}

void intuition_run(void* state) {
    IntuitionState* i = (IntuitionState*)state;
    SystemContext* ctx = agi_context();
    if (!i || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    ReasoningState* r = reasoning_module_state();
    BrainState* b = brain_module_state();

    
    if (b && b->global_activity > 0.4f && rand() % 100 < 10) {
        const char* intuitions[] = {
            "this_is_important",
            "follow_this_path",
            "something_feels_right",
            "trust_the_process",
            "pattern_recognized"
        };
        float conf = 0.3f + (rand() % 70) / 100.0f;
        intuition_receive(i, intuitions[rand() % 5], conf);
    }

    
    intuition_evaluate(i);

    
    if (i->intuition_count > 10) {
        i->trust_level += 0.01f;
    }

    
    if (i->trust_level > 0.6f) {
        emit_action(ctx, 1, i->trust_level * 0.25f, 32);
    }
}

void intuition_cleanup(void* state) {
    IntuitionState* i = (IntuitionState*)state;
    if (i) {
        printf("[Intuition] Count: %d, Trust: %.2f\n", i->intuition_count, i->trust_level);
    }
}

IntuitionState* intuition_module_state(void) {
    return &intuition_state;
}

Module* intuition_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "intuition", &intuition_state, intuition_init, intuition_run, intuition_cleanup);
    }
    return &m;
}