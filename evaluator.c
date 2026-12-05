#include "evaluator.h"
#include <string.h>

static EvaluatorState state = {0};

void evaluator_init(void* state_ptr) {
    EvaluatorState* ev = (EvaluatorState*)state_ptr;
    if (!ev) return;
    memset(ev, 0, sizeof(EvaluatorState));
}

void evaluator_run(void* state_ptr) {
    EvaluatorState* ev = (EvaluatorState*)state_ptr;
    if (ev) evaluator_score(ev);
}

void evaluator_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int evaluator_set_metric(EvaluatorState* ev, const char* name, float value, float weight) {
    if (!ev || !name) return -1;
    for (int i = 0; i < ev->metric_count; i++) {
        if (strcmp(ev->metrics[i].name, name) == 0) {
            ev->metrics[i].value = value;
            ev->metrics[i].weight = weight;
            return i;
        }
    }
    if (ev->metric_count >= EVALUATOR_MAX_METRICS) return -1;
    EvaluatorMetric* m = &ev->metrics[ev->metric_count++];
    strncpy(m->name, name, sizeof(m->name) - 1);
    m->name[sizeof(m->name) - 1] = '\0';
    m->value = value;
    m->weight = weight;
    return ev->metric_count - 1;
}

float evaluator_score(EvaluatorState* ev) {
    if (!ev || ev->metric_count == 0) return 0.0f;
    float total = 0.0f;
    float weight_total = 0.0f;
    for (int i = 0; i < ev->metric_count; i++) {
        total += ev->metrics[i].value * ev->metrics[i].weight;
        weight_total += ev->metrics[i].weight;
    }
    ev->last_score = weight_total > 0.0f ? total / weight_total : 0.0f;
    ev->evaluation_count++;
    return ev->last_score;
}

float evaluator_get_metric(EvaluatorState* ev, const char* name) {
    if (!ev || !name) return 0.0f;
    for (int i = 0; i < ev->metric_count; i++) {
        if (strcmp(ev->metrics[i].name, name) == 0) return ev->metrics[i].value;
    }
    return 0.0f;
}

EvaluatorState* evaluator_module_state(void) {
    return &state;
}

Module* evaluator_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "evaluator", &state, evaluator_init, evaluator_run, evaluator_cleanup);
    }
    return &m;
}
