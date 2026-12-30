#ifndef CONSCIOUSNESS_H
#define CONSCIOUSNESS_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_AWARENESS 8

typedef struct {
    char focus[64];
    float attention;
    time_t timestamp;
} Awareness;

typedef struct {
    int level;
    float metacognition;
    float self_reflection;
    char subject_self[64];
    Awareness current_focus[MAX_AWARENESS];
    int focus_index;
    time_t last_conscious_thought;
    int thought_depth;
} ConsciousnessState;

void consciousness_init(void* state);
void consciousness_run(void* state);
void consciousness_cleanup(void* state);

void consciousness_notice(ConsciousnessState* c, const char* stimulus);
void consciousness_attend_to(ConsciousnessState* c, const char* subject);
void consciousness_reflect(ConsciousnessState* c, const char* thought);
const char* consciousness_current_focus(ConsciousnessState* c);

/* Real handler (dummy-handler tranche 5): MSG_NOTIFY with exact
 * NUL-terminated stimulus text notices that stimulus
 * (consciousness_notice); a known stimulus refreshes, a new one is
 * recorded while capacity remains. The handler derives no level,
 * metacognition, or self-reflection from it: those are never moved
 * by message or by consciousness_run. Any other type, malformed or
 * overlong text, or a full focus table with a new stimulus is
 * rejected (-1) with state untouched. */
int consciousness_handle_message(const Message* msg);

ConsciousnessState* consciousness_module_state(void);
Module* consciousness_module(void);

#endif
