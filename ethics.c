#include "ethics.h"
#include <string.h>
#include <time.h>

static EthicsState state = {0};

void ethics_init(void* st) {
    EthicsState* e = (EthicsState*)st;
    memset(e, 0, sizeof(EthicsState));
    e->ethical_score = 0.5f;
    e->last_reasoning = time(NULL);
}

void ethics_run(void* st) {
    EthicsState* e = (EthicsState*)st;
    for (int i = 0; i < e->principle_count; i++) {
        if (e->principles[i].times_upheld > 5) {
            e->principles[i].weight += 0.02f;
            if (e->principles[i].weight > 1.0f) e->principles[i].weight = 1.0f;
        }
    }
}

void ethics_cleanup(void* st) {
    (void)st;
}

int ethics_add_principle(EthicsState* e, const char* principle, float weight) {
    if (!e || !principle || e->principle_count >= MAX_ETHICAL_PRINCIPLES) return -1;
    strncpy(e->principles[e->principle_count].principle, principle, MAX_PRINCIPLE_LEN - 1);
    e->principles[e->principle_count].principle[MAX_PRINCIPLE_LEN - 1] = '\0';
    e->principles[e->principle_count].weight = weight;
    e->principles[e->principle_count].times_upheld = 0;
    e->principles[e->principle_count].established = time(NULL);
    e->principle_count++;
    return 0;
}

int ethics_add_dilemma(EthicsState* e, const char* dilemma) {
    if (!e || !dilemma || e->dilemma_count >= MAX_DILEMMAS) return -1;
    strncpy(e->dilemmas[e->dilemma_count].dilemma, dilemma, 127);
    e->dilemmas[e->dilemma_count].dilemma[127] = '\0';
    e->dilemmas[e->dilemma_count].resolved = 0;
    e->dilemmas[e->dilemma_count].resolution_confidence = 0.0f;
    e->dilemmas[e->dilemma_count].timestamp = time(NULL);
    e->dilemma_count++;
    return 0;
}

int ethics_resolve_dilemma(EthicsState* e, int index, float confidence) {
    if (!e || index < 0 || index >= e->dilemma_count) return -1;
    e->dilemmas[index].resolved = 1;
    e->dilemmas[index].resolution_confidence = confidence;
    if (confidence > 0.5f) {
        e->ethical_score += 0.05f;
        if (e->ethical_score > 1.0f) e->ethical_score = 1.0f;
    }
    return 0;
}

float ethics_evaluate(EthicsState* e, const char* action) {
    if (!e || !action) return 0.5f;
    float score = 0.5f;
    int matched = 0;
    for (int i = 0; i < e->principle_count; i++) {
        if (strstr(e->principles[i].principle, action)) {
            score += e->principles[i].weight * 0.1f;
            e->principles[i].times_upheld++;
            matched++;
        }
    }
    return matched > 0 ? (score > 1.0f ? 1.0f : score) : 0.5f;
}

EthicsState* ethics_module_state(void) {
    return &state;
}

Module* ethics_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ethics", &state, ethics_init, ethics_run, ethics_cleanup);
    }
    return &m;
}
