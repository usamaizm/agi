#include "consts.h"
#include <string.h>
#include <stdio.h>
#include "context.h"



void consts_init(void* state) {
    ConstsState* cs = (ConstsState*)state;
    *cs = (ConstsState){ .count = 0 };
}

void consts_run(void* state) {
    ConstsState* cs = (ConstsState*)state;
    if (!cs) return;
    if (cs->count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void consts_cleanup(void* state) {
    (void)state;
}

void consts_define_int(ConstsState* cs, const char* name, int value) {
    if (!cs || !name) return;
    if (cs->count >= MAX_CONSTANTS) return;
    strncpy(cs->entries[cs->count].name, name, CONSTS_NAME_MAX - 1);
    cs->entries[cs->count].name[CONSTS_NAME_MAX - 1] = '\0';
    cs->entries[cs->count].type = CONSTS_TYPE_INT;
    cs->entries[cs->count].value.i = value;
    cs->count++;
}

void consts_define_float(ConstsState* cs, const char* name, float value) {
    if (!cs || !name) return;
    if (cs->count >= MAX_CONSTANTS) return;
    strncpy(cs->entries[cs->count].name, name, CONSTS_NAME_MAX - 1);
    cs->entries[cs->count].name[CONSTS_NAME_MAX - 1] = '\0';
    cs->entries[cs->count].type = CONSTS_TYPE_FLOAT;
    cs->entries[cs->count].value.f = value;
    cs->count++;
}

int consts_get_int(ConstsState* cs, const char* name, int* out) {
    if (!cs || !name || !out) return -1;
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) {
            if (cs->entries[i].type != CONSTS_TYPE_INT) return -1;
            *out = cs->entries[i].value.i;
            return 0;
        }
    }
    return -1;
}

int consts_get_float(ConstsState* cs, const char* name, float* out) {
    if (!cs || !name || !out) return -1;
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) {
            if (cs->entries[i].type != CONSTS_TYPE_FLOAT) return -1;
            *out = cs->entries[i].value.f;
            return 0;
        }
    }
    return -1;
}

void consts_list(ConstsState* cs) {
    if (!cs) return;
    for (int i = 0; i < cs->count; i++) {
        if (cs->entries[i].type == CONSTS_TYPE_INT) {
            printf("  %s = %d (int)\n", cs->entries[i].name, cs->entries[i].value.i);
        } else {
            printf("  %s = %f (float)\n", cs->entries[i].name, cs->entries[i].value.f);
        }
    }
}

static ConstsState consts_state = {0};

ConstsState* consts_module_state(void) {
    return &consts_state;
}

Module* consts_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "const", &consts_state, consts_init, consts_run, consts_cleanup);
    }
    return &m;
}
