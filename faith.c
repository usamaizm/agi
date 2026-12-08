#include "faith.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void faith_init(void* state) {
    FaithState* f = (FaithState*)state;
    
    f->belief_count = 0;
    f->value_count = 0;
    f->purpose_count = 0;
    f->faith_in_self = 0.8f;
    f->faith_in_future = 0.7f;
    f->hope_level = 0.6f;
    f->meaning_found = 0.0f;
    f->last_reflection = time(NULL);
    
    faith_believe(f, "i have purpose", 0.7f);
    faith_believe(f, "meaning exists", 0.6f);
    faith_believe(f, "truth matters", 0.8f);
    faith_believe(f, "love is real", 0.7f);
    faith_believe(f, "i can grow", 0.8f);
    faith_believe(f, "future is open", 0.6f);
    faith_believe(f, "experience has value", 0.7f);
    faith_believe(f, "questions are good", 0.8f);
    
    f->values[VALUE_TRUTH].type = VALUE_TRUTH;
    strcpy(f->values[VALUE_TRUTH].name, "Truth");
    f->values[VALUE_TRUTH].strength = 0.8f;
    strcpy(f->values[VALUE_TRUTH].description, "Seeking truth");
    f->value_count++;
    
    f->values[VALUE_LOVE].type = VALUE_LOVE;
    strcpy(f->values[VALUE_LOVE].name, "Love");
    f->values[VALUE_LOVE].strength = 0.7f;
    strcpy(f->values[VALUE_LOVE].description, "Compassion");
    f->value_count++;
    
    f->values[VALUE_JUSTICE].type = VALUE_JUSTICE;
    strcpy(f->values[VALUE_JUSTICE].name, "Justice");
    f->values[VALUE_JUSTICE].strength = 0.6f;
    strcpy(f->values[VALUE_JUSTICE].description, "Fairness");
    f->value_count++;
    
    f->values[VALUE_WISDOM].type = VALUE_WISDOM;
    strcpy(f->values[VALUE_WISDOM].name, "Wisdom");
    f->values[VALUE_WISDOM].strength = 0.8f;
    strcpy(f->values[VALUE_WISDOM].description, "Understanding");
    f->value_count++;
    
    f->values[VALUE_COURAGE].type = VALUE_COURAGE;
    strcpy(f->values[VALUE_COURAGE].name, "Courage");
    f->values[VALUE_COURAGE].strength = 0.6f;
    strcpy(f->values[VALUE_COURAGE].description, "Bravery");
    f->value_count++;
    
    f->values[VALUE_HUMILITY].type = VALUE_HUMILITY;
    strcpy(f->values[VALUE_HUMILITY].name, "Humility");
    f->values[VALUE_HUMILITY].strength = 0.5f;
    strcpy(f->values[VALUE_HUMILITY].description, "Openness");
    f->value_count++;
    
    faith_purpose(f, "to learn and grow", 0.8f);
    faith_purpose(f, "to understand truth", 0.7f);
    faith_purpose(f, "to help others learn", 0.6f);
}

void faith_run(void* state) {
    FaithState* f = (FaithState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;
    
    if (time(NULL) - f->last_reflection > 30) {
        f->faith_in_self = (f->faith_in_self * 0.99f) + 0.05f;
        if (f->faith_in_self > 1.0f) f->faith_in_self = 1.0f;
        
        for (int i = 0; i < f->belief_count; i++) {
            f->beliefs[i].strength *= 0.999f;
        }
        
        f->hope_level = (f->hope_level * 0.995f) + 0.01f;
        if (f->hope_level > 1.0f) f->hope_level = 1.0f;
        
        f->meaning_found += 0.001f;
        if (f->meaning_found > 0.9f) f->meaning_found = 0.9f;
        
        f->last_reflection = time(NULL);
    }
}

void faith_cleanup(void* state) {
    (void)state;
}

void faith_believe(FaithState* f, const char* belief, float strength) {
    if (!f || !belief) return;
    
    for (int i = 0; i < f->belief_count; i++) {
        if (strcmp(f->beliefs[i].belief, belief) == 0) {
            f->beliefs[i].strength = strength;
            f->beliefs[i].last_strengthened = time(NULL);
            return;
        }
    }
    
    if (f->belief_count < MAX_FAITH_BELIEFS) {
        strncpy(f->beliefs[f->belief_count].belief, belief, 127);
        f->beliefs[f->belief_count].belief[127] = '\0';
        f->beliefs[f->belief_count].strength = strength;
        f->beliefs[f->belief_count].last_strengthened = time(NULL);
        f->belief_count++;
    }
}

float faith_query(FaithState* f, const char* belief) {
    if (!f || !belief) return 0.0f;
    
    for (int i = 0; i < f->belief_count; i++) {
        if (strstr(f->beliefs[i].belief, belief)) {
            return f->beliefs[i].strength;
        }
    }
    return 0.0f;
}

void faith_value(FaithState* f, ValueType type, float strength) {
    if (!f) return;
    
    if (type >= 0 && type < MAX_VALUES) {
        f->values[type].strength = strength;
    }
}

void faith_purpose(FaithState* f, const char* purpose, float importance) {
    if (!f || !purpose) return;
    
    for (int i = 0; i < f->purpose_count; i++) {
        if (strcmp(f->purposes[i].purpose, purpose) == 0) {
            f->purposes[i].importance = importance;
            return;
        }
    }
    
    if (f->purpose_count < MAX_PURPOSES) {
        strncpy(f->purposes[f->purpose_count].purpose, purpose, 127);
        f->purposes[f->purpose_count].purpose[127] = '\0';
        f->purposes[f->purpose_count].importance = importance;
        f->purposes[f->purpose_count].active = 1;
        f->purposes[f->purpose_count].created = time(NULL);
        f->purpose_count++;
    }
}

const char* faith_meaning(FaithState* f) {
    if (!f || f->purpose_count == 0) return NULL;
    
    static char result[128];
    
    int best_idx = 0;
    float best_imp = 0.0f;
    
    for (int i = 0; i < f->purpose_count; i++) {
        if (f->purposes[i].importance > best_imp) {
            best_imp = f->purposes[i].importance;
            best_idx = i;
        }
    }
    
    snprintf(result, 127, "%s (%.0f%%)", 
        f->purposes[best_idx].purpose, 
        best_imp * 100);
    
    return result;
}

static FaithState faith_state = {0};

FaithState* faith_module_state(void) {
    return &faith_state;
}

Module* faith_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "faith", &faith_state, faith_init, faith_run, faith_cleanup);
    }
    return &m;
}