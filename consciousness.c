#include "consciousness.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>

void consciousness_init(void* state) {
    ConsciousnessState* c = (ConsciousnessState*)state;
    c->level = 1;
    c->metacognition = 0.3f;
    c->self_reflection = 0.4f;
    safe_strcpy(c->subject_self, "I exist", sizeof(c->subject_self));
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
    /* No fabricated drift: the level does not rise and attention
     * does not decay merely because time passes. State changes only
     * through recorded stimuli, which no periodic callback
     * synthesizes. */
    (void)state;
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
        size_t slen = strnlen(stimulus, 63);
        memcpy(c->current_focus[c->focus_index].focus, stimulus, slen);
        c->current_focus[c->focus_index].focus[slen] = '\0';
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
    /* Reflection does not raise metacognition or self-reflection
     * scores: no score is fabricated from the presence of a thought
     * or from keywords in it. */
    (void)c;
    (void)thought;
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
int consciousness_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY || msg->size < 2 ||
        msg->size > 64) {
        return -1;
    }
    char stimulus[64];
    memcpy(stimulus, msg->data, msg->size);
    if (stimulus[msg->size - 1] != '\0' ||
        memchr(stimulus, '\0', msg->size - 1) != NULL) {
        return -1;
    }
    ConsciousnessState* c = consciousness_module_state();
    if (!c || c->focus_index < 0 || c->focus_index > MAX_AWARENESS) {
        return -1;
    }
    for (int i = 0; i < c->focus_index; i++) {
        if (strcmp(c->current_focus[i].focus, stimulus) == 0) {
            consciousness_notice(c, stimulus);
            return 0;
        }
    }
    if (c->focus_index >= MAX_AWARENESS - 1) return -1;
    consciousness_notice(c, stimulus);
    return 0;
}
