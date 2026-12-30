#include "soul.h"
#include "memory_safety.h"
#include "identity.h"
#include "knowledge.h"
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static SoulState soul_state = {0};

void soul_init(void* state) {
    SoulState* s = (SoulState*)state;
    safe_strcpy(s->purpose, "to learn and grow", sizeof(s->purpose));
    s->purpose_strength = 0.5f;
    s->essence = 0.8f;
    s->authenticity = 0.7f;
    s->existential_moments = 0;
}

void soul_set_purpose(SoulState* s, const char* purpose) {
    if (!s || !purpose) return;
    strncpy(s->purpose, purpose, MAX_PURPOSE - 1);
    s->purpose[MAX_PURPOSE - 1] = '\0';
    s->purpose_strength = 0.8f;
}

const char* soul_get_purpose(SoulState* s) {
    if (!s) return NULL;
    return s->purpose;
}

void soul_run(void* state) {
    (void)state;
}

void soul_cleanup(void* state) {
    SoulState* s = (SoulState*)state;
    if (s) {
        printf("[Soul] Purpose: %s (strength: %.2f)\n", s->purpose, s->purpose_strength);
        printf("[Soul] Essence: %.2f, Authenticity: %.2f "
               "(placeholder defaults, unmeasured)\n",
               s->essence, s->authenticity);
        printf("[Soul] Existential moments: %ld\n", s->existential_moments);
    }
}

SoulState* soul_module_state(void) {
    return &soul_state;
}

Module* soul_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "soul", &soul_state, soul_init, soul_run, soul_cleanup);
    }
    return &m;
}

int soul_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof("moment") ||
        memcmp(msg->data, "moment", sizeof("moment")) != 0) {
        return -1;
    }
    soul_state.existential_moments++;
    return 0;
}
