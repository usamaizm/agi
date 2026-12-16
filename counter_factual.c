#include "counter_factual.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

static CounterFactualState cf_state = {0};

void counter_factual_init(void* state) {
    CounterFactualState* cs = (CounterFactualState*)state;
    if (!cs) return;
    memset(cs, 0, sizeof(CounterFactualState));
    cs->imagination_depth = 0.3f;
    cs->learning_rate = 0.1f;
}

void counter_factual_run(void* state) {
    CounterFactualState* cs = (CounterFactualState*)state;
    if (!cs) return;
    if (cs->total_generated > 0 && cs->scenario_count > 0) {
        float utility_ratio = cs->useful_count / (float)cs->total_generated;
        if (utility_ratio > 0.3f) {
            cs->imagination_depth = fminf(1.0f, cs->imagination_depth + 0.01f);
        }
        /* Milestone D (D2): the learning_rate rule that lived here
         * is relocated to learning_adapt_rate() and is driven only
         * by scored prediction outcomes. The CounterFactualState
         * learning_rate field and its init assignment stay (inert):
         * removing the field would change the counterfactuals.dat
         * format. The 5% random reward emission is removed as
         * theater (DQ2: a scalar reward is not a scored outcome,
         * and the reward pipeline has no readers). */
    }
}

void counter_factual_cleanup(void* state) {
    (void)state;
}

int counter_factual_generate(CounterFactualState* cs, const char* antecedent, const char* actual, const char* imagined) {
    if (!cs || !antecedent || !actual || !imagined) return -1;

    for (int i = 0; i < cs->scenario_count; i++) {
        if (strcmp(cs->scenarios[i].antecedent, antecedent) == 0) {
            cs->scenarios[i].confidence = fminf(1.0f, cs->scenarios[i].confidence + 0.05f);
            return i;
        }
    }

    if (cs->scenario_count >= COUNTER_FACTUAL_MAX_SCENARIOS) return -1;

    CounterFactual* cf = &cs->scenarios[cs->scenario_count++];
    safe_strcpy(cf->antecedent, antecedent, COUNTER_FACTUAL_TEXT_MAX);
    safe_strcpy(cf->actual, actual, COUNTER_FACTUAL_TEXT_MAX);
    safe_strcpy(cf->imagined, imagined, COUNTER_FACTUAL_TEXT_MAX);
    cf->confidence = 0.3f + ((float)rand() / RAND_MAX) * 0.4f;
    cf->utility = 0.0f;
    cf->generated = time(NULL);
    cf->times_used = 0;
    cs->total_generated++;
    return cs->scenario_count - 1;
}

int counter_factual_generate_from_relation(CounterFactualState* cs, const char* cause, const char* effect) {
    if (!cs || !cause || !effect) return -1;
    char buf[COUNTER_FACTUAL_TEXT_MAX + 32];
    char antecedent[COUNTER_FACTUAL_TEXT_MAX], actual[COUNTER_FACTUAL_TEXT_MAX], imagined[COUNTER_FACTUAL_TEXT_MAX];
    safe_snprintf(buf, sizeof(buf), "What if %s was different?", cause);
    safe_strcpy(antecedent, buf, COUNTER_FACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "%s leads to %s", cause, effect);
    safe_strcpy(actual, buf, COUNTER_FACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "If no %s then no %s", cause, effect);
    safe_strcpy(imagined, buf, COUNTER_FACTUAL_TEXT_MAX);
    return counter_factual_generate(cs, antecedent, actual, imagined);
}

const CounterFactual* counter_factual_get_best(CounterFactualState* cs) {
    if (!cs || cs->scenario_count == 0) return NULL;
    int best = 0;
    for (int i = 1; i < cs->scenario_count; i++) {
        float best_score = cs->scenarios[best].confidence + cs->scenarios[best].utility;
        float curr_score = cs->scenarios[i].confidence + cs->scenarios[i].utility;
        if (curr_score > best_score) best = i;
    }
    return &cs->scenarios[best];
}

void counter_factual_mark_useful(CounterFactualState* cs, int index) {
    if (!cs || index < 0 || index >= cs->scenario_count) return;
    cs->scenarios[index].utility = fminf(1.0f, cs->scenarios[index].utility + 0.2f);
    cs->scenarios[index].times_used++;
    cs->useful_count++;
}

int counter_factual_count(CounterFactualState* cs) {
    return cs ? cs->scenario_count : 0;
}

float counter_factual_get_utility(CounterFactualState* cs) {
    if (!cs || cs->total_generated == 0) return 0.0f;
    return (float)cs->useful_count / (float)cs->total_generated;
}

void counter_factual_imagine_alternatives(CounterFactualState* cs, const char* situation) {
    if (!cs || !situation) return;
    const char* prefixes[] = {"What if", "Suppose", "Imagine"};
    const char* suffixes[] = {"was different", "had not happened", "was reversed"};
    int pi = rand() % 3;
    int si = rand() % 3;
    char buf[COUNTER_FACTUAL_TEXT_MAX + 32];
    char ant[COUNTER_FACTUAL_TEXT_MAX], act[COUNTER_FACTUAL_TEXT_MAX], img[COUNTER_FACTUAL_TEXT_MAX];
    safe_snprintf(buf, sizeof(buf), "%s %s %s", prefixes[pi], situation, suffixes[si]);
    safe_strcpy(ant, buf, COUNTER_FACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "Actually %s happened", situation);
    safe_strcpy(act, buf, COUNTER_FACTUAL_TEXT_MAX);
    safe_snprintf(buf, sizeof(buf), "%s would differ", situation);
    safe_strcpy(img, buf, COUNTER_FACTUAL_TEXT_MAX);
    counter_factual_generate(cs, ant, act, img);
}

CounterFactualState* counter_factual_module_state(void) {
    return &cf_state;
}

Module* counter_factual_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        /* Keep the internal identity aligned with the generated registry port. */
        module_create(&m, "counter_factual", &cf_state, counter_factual_init, counter_factual_run, counter_factual_cleanup);
    }
    return &m;
}
