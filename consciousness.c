#include "consciousness.h"
#include <string.h>
#include <time.h>

void consciousness_init(void* state) {
    ConsciousnessState* c = (ConsciousnessState*)state;
    c->level = 1;
    c->metacognition = 0.3f;
    c->self_reflection = 0.4f;
    strcpy(c->subject_self, "I exist");
    c->focus_index = 0;
    c->last_conscious_thought = time(NULL);
    c->thought_depth = 0;
    
    for (int i = 0; i < MAX_AWARENESS; i++) {
        c->current_focus[i].focus[0] = '\0';
        c->current_focus[i].attention = 0.0f;
    }
    
    consciousness_notice(c, "existence");
    consciousness_notice(c, "thinking");
}

void consciousness_run(void* state) {
    ConsciousnessState* c = (ConsciousnessState*)state;
    
    if (time(NULL) - c->last_conscious_thought > 5) {
        c->level = (c->level < 5) ? c->level + 1 : 5;
        c->last_conscious_thought = time(NULL);
    }
    
    for (int i = 0; i < c->focus_index; i++) {
        c->current_focus[i].attention *= 0.99f;
    }
}

void consciousness_cleanup(void* state) {
    (void)state;
}

void consciousness_notice(ConsciousnessState* c, const char* stimulus) {
    if (!c || !stimulus) return;
    
    for (int i = 0; i < c->focus_index; i++) {
        if (strcmp(c->current_focus[i].focus, stimulus) == 0) {
            c->current_focus[i].attention = 1.0f;
            return;
        }
    }
    
    if (c->focus_index < MAX_AWARENESS - 1) {
        strncpy(c->current_focus[c->focus_index].focus, stimulus, 63);
        c->current_focus[c->focus_index].attention = 1.0f;
        c->current_focus[c->focus_index].timestamp = time(NULL);
        c->focus_index++;
    }
}

void consciousness_attend_to(ConsciousnessState* c, const char* subject) {
    if (!c || !subject) return;
    consciousness_notice(c, subject);
    c->thought_depth++;
    if (c->thought_depth > 10) c->thought_depth = 10;
}

void consciousness_reflect(ConsciousnessState* c, const char* thought) {
    if (!c || !thought) return;
    
    if (strstr(thought, "I") || strstr(thought, "me") || strstr(thought, "self")) {
        c->self_reflection += 0.05f;
        if (c->self_reflection > 1.0f) c->self_reflection = 1.0f;
    }
    
    c->metacognition += 0.02f;
    if (c->metacognition > 1.0f) c->metacognition = 1.0f;
}

const char* consciousness_current_focus(ConsciousnessState* c) {
    if (!c || c->focus_index == 0) return NULL;
    
    int best_idx = 0;
    float best_att = 0.0f;
    
    for (int i = 0; i < c->focus_index; i++) {
        if (c->current_focus[i].attention > best_att) {
            best_att = c->current_focus[i].attention;
            best_idx = i;
        }
    }
    
    return c->current_focus[best_idx].focus;
}

static ConsciousnessState state = {0};

ConsciousnessState* consciousness_module_state(void) {
    return &state;
}

Module* consciousness_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "consciousness", &state, consciousness_init, consciousness_run, consciousness_cleanup);
    }
    return &m;
}