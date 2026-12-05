#include "counterfactual.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

static CounterfactualState cf_state = {0};

void counterfactual_init(void* state) {
    CounterfactualState* cs = (CounterfactualState*)state;
    memset(cs, 0, sizeof(CounterfactualState));
    cs->imagination_depth = 0.3f;
    cs->learning_rate = 0.1f;
}

void counterfactual_run(void* state) {
    CounterfactualState* cs = (CounterfactualState*)state;
    if (!cs) return;
    if (cs->total_generated > 0 && cs->scenario_count > 0) {
        float utility_ratio = cs->useful_count / (float)cs->total_generated;
        if (utility_ratio > 0.3f) {
            cs->imagination_depth = fminf(1.0f, cs->imagination_depth + 0.01f);
        }
        cs->learning_rate = fminf(1.0f, cs->learning_rate + (utility_ratio * 0.02f));
    }
    SystemContext* ctx = agi_context();
    if (ctx && cs->scenario_count > 0 && rand() % 100 < 5) {
        emit_action(ctx, ACTION_REWARD, cs->imagination_depth * 0.1f, 0);
    }
}

void counterfactual_cleanup(void* state) {
    (void)state;
}

int counterfactual_generate(CounterfactualState* cs, const char* antecedent, const char* actual, const char* imagined) {
    if (!cs || !antecedent || !actual || !imagined) return -1;

    for (int i = 0; i < cs->scenario_count; i++) {
        if (strcmp(cs->scenarios[i].antecedent, antecedent) == 0) {
            cs->scenarios[i].confidence = fminf(1.0f, cs->scenarios[i].confidence + 0.05f);
            return i;
        }
    }

    if (cs->scenario_count >= COUNTERFACTUAL_MAX_SCENARIOS) return -1;

    Counterfactual* cf = &cs->scenarios[cs->scenario_count++];
    safe_strcpy(cf->antecedent, antecedent, COUNTERFACTUAL_TEXT_MAX);
    safe_strcpy(cf->actual, actual, COUNTERFACTUAL_TEXT_MAX);
    safe_strcpy(cf->imagined, imagined, COUNTERFACTUAL_TEXT_MAX);
    cf->confidence = 0.3f + ((float)rand() / RAND_MAX) * 0.4f;
    cf->utility = 0.0f;
    cf->generated = time(NULL);
    cf->times_used = 0;
    cs->total_generated++;
    return cs->scenario_count - 1;
}

int counterfactual_generate_from_relation(CounterfactualState* cs, const char* cause, const char* effect) {
    if (!cs || !cause || !effect) return -1;
    char buf[COUNTERFACTUAL_TEXT_MAX + 32];
    char antecedent[COUNTERFACTUAL_TEXT_MAX], actual[COUNTERFACTUAL_TEXT_MAX], imagined[COUNTERFACTUAL_TEXT_MAX];
    safe_snprintf(buf, sizeof(buf), "What if %s was different?", cause);
    safe_strcpy(antecedent, buf, COUNTERFACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "%s leads to %s", cause, effect);
    safe_strcpy(actual, buf, COUNTERFACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "If no %s then no %s", cause, effect);
    safe_strcpy(imagined, buf, COUNTERFACTUAL_TEXT_MAX);
    return counterfactual_generate(cs, antecedent, actual, imagined);
}

const Counterfactual* counterfactual_get_best(CounterfactualState* cs) {
    if (!cs || cs->scenario_count == 0) return NULL;
    int best = 0;
    for (int i = 1; i < cs->scenario_count; i++) {
        float best_score = cs->scenarios[best].confidence + cs->scenarios[best].utility;
        float curr_score = cs->scenarios[i].confidence + cs->scenarios[i].utility;
        if (curr_score > best_score) best = i;
    }
    return &cs->scenarios[best];
}

void counterfactual_mark_useful(CounterfactualState* cs, int index) {
    if (!cs || index < 0 || index >= cs->scenario_count) return;
    cs->scenarios[index].utility = fminf(1.0f, cs->scenarios[index].utility + 0.2f);
    cs->scenarios[index].times_used++;
    cs->useful_count++;
}

int counterfactual_count(CounterfactualState* cs) {
    return cs ? cs->scenario_count : 0;
}

float counterfactual_get_utility(CounterfactualState* cs) {
    if (!cs || cs->total_generated == 0) return 0.0f;
    return (float)cs->useful_count / (float)cs->total_generated;
}

void counterfactual_imagine_alternatives(CounterfactualState* cs, const char* situation) {
    if (!cs || !situation) return;
    const char* prefixes[] = {"What if", "Suppose", "Imagine"};
    const char* suffixes[] = {"was different", "had not happened", "was reversed"};
    int pi = rand() % 3;
    int si = rand() % 3;
    char buf[COUNTERFACTUAL_TEXT_MAX + 32];
    char ant[COUNTERFACTUAL_TEXT_MAX], act[COUNTERFACTUAL_TEXT_MAX], img[COUNTERFACTUAL_TEXT_MAX];
    safe_snprintf(buf, sizeof(buf), "%s %s %s", prefixes[pi], situation, suffixes[si]);
    safe_strcpy(ant, buf, COUNTERFACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "Actually %s happened", situation);
    safe_strcpy(act, buf, COUNTERFACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "%s would differ", situation);
    safe_strcpy(img, buf, COUNTERFACTUAL_TEXT_MAX);
    counterfactual_generate(cs, ant, act, img);
}

CounterfactualState* counterfactual_module_state(void) {
    return &cf_state;
}

Module* counterfactual_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "counterfactual", &cf_state, counterfactual_init, counterfactual_run, counterfactual_cleanup);
    }
    return &m;
}
