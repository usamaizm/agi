#include "logic.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static LogicState state = {0};

void logic_init(void* st) {
    LogicState* l = (LogicState*)st;
    memset(l, 0, sizeof(LogicState));
    l->logical_consistency = 0.7f;
    l->last_reasoning = time(NULL);
}

void logic_run(void* st) {
    LogicState* l = (LogicState*)st;
    int valid_count = 0;
    for (int i = 0; i < l->syllogism_count; i++) {
        if (l->syllogisms[i].validity == LOGIC_VALID) valid_count++;
    }
    l->logical_consistency = l->syllogism_count > 0
        ? (float)valid_count / l->syllogism_count : 0.7f;
}

void logic_cleanup(void* st) {
    (void)st;
}

int logic_add_premise(LogicState* l, const char* premise, float truth) {
    if (!l || !premise || l->premise_count >= MAX_PREMISES) return -1;
    for (int i = 0; i < l->premise_count; i++) {
        if (strcmp(l->premises[i].premise, premise) == 0) {
            l->premises[i].truth_value = (l->premises[i].truth_value + truth) * 0.5f;
            return i;
        }
    }
    strncpy(l->premises[l->premise_count].premise, premise, MAX_PREMISE_LEN - 1);
    l->premises[l->premise_count].premise[MAX_PREMISE_LEN - 1] = '\0';
    l->premises[l->premise_count].truth_value = truth;
    l->premises[l->premise_count].asserted = time(NULL);
    l->premise_count++;
    return l->premise_count - 1;
}

int logic_form_syllogism(LogicState* l, const char* conclusion) {
    if (!l || !conclusion || l->syllogism_count >= MAX_SYLLOGISMS) return -1;
    Syllogism* s = &l->syllogisms[l->syllogism_count];
    s->premise_count = l->premise_count;
    for (int i = 0; i < l->premise_count; i++) {
        s->premises[i] = l->premises[i];
    }
    strncpy(s->conclusion, conclusion, MAX_CONCLUSION_LEN - 1);
    s->conclusion[MAX_CONCLUSION_LEN - 1] = '\0';
    s->confidence = 0.0f;
    for (int i = 0; i < l->premise_count; i++) {
        s->confidence += l->premises[i].truth_value;
    }
    if (l->premise_count > 0) s->confidence /= l->premise_count;
    s->validity = LOGIC_UNDETERMINED;
    s->formed = time(NULL);
    l->syllogism_count++;
    return l->syllogism_count - 1;
}

LogicValidity logic_validate(LogicState* l, int syllogism_index) {
    if (!l || syllogism_index < 0 || syllogism_index >= l->syllogism_count) return LOGIC_UNDETERMINED;
    Syllogism* s = &l->syllogisms[syllogism_index];
    if (s->confidence >= 0.7f) {
        s->validity = LOGIC_VALID;
    } else if (s->confidence <= 0.3f) {
        s->validity = LOGIC_INVALID;
    } else {
        s->validity = LOGIC_UNDETERMINED;
    }
    return s->validity;
}

int logic_detect_fallacy(LogicState* l, const char* fallacy) {
    if (!l || !fallacy || l->fallacy_count >= MAX_FALLACIES) return -1;
    for (int i = 0; i < l->fallacy_count; i++) {
        if (strcmp(l->fallacies[i].fallacy, fallacy) == 0) {
            l->fallacies[i].detected_count++;
            return i;
        }
    }
    strncpy(l->fallacies[l->fallacy_count].fallacy, fallacy, MAX_FALLACY_LEN - 1);
    l->fallacies[l->fallacy_count].fallacy[MAX_FALLACY_LEN - 1] = '\0';
    l->fallacies[l->fallacy_count].detected_count = 1;
    l->fallacy_count++;
    return l->fallacy_count - 1;
}

float logic_get_consistency(LogicState* l) {
    return l ? l->logical_consistency : 0.0f;
}

int logic_infer(LogicState* l, const char* antecedent, const char* consequent) {
    if (!l || !antecedent || !consequent) return -1;
    char premise[MAX_PREMISE_LEN];
    snprintf(premise, MAX_PREMISE_LEN, "if %s then %s", antecedent, consequent);
    logic_add_premise(l, premise, 0.8f);
    return logic_form_syllogism(l, consequent);
}

LogicState* logic_module_state(void) {
    return &state;
}

Module* logic_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "logic", &state, logic_init, logic_run, logic_cleanup);
    }
    return &m;
}
