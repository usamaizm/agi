#include "const.h"
#include <string.h>
#include <stdio.h>
#include "context.h"



void const_init(void* state) {
    ConstState* cs = (ConstState*)state;
    *cs = (ConstState){ .count = 0 };
}

void const_run(void* state) {
    ConstState* cs = (ConstState*)state;
    if (!cs) return;
    if (cs->count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void const_cleanup(void* state) {
    (void)state;
}

void const_define_int(ConstState* cs, const char* name, int value) {
    if (!cs || !name) return;
    if (cs->count >= MAX_CONSTANTS) return;
    strncpy(cs->entries[cs->count].name, name, CONST_NAME_MAX - 1);
    cs->entries[cs->count].name[CONST_NAME_MAX - 1] = '\0';
    cs->entries[cs->count].type = CONST_TYPE_INT;
    cs->entries[cs->count].value.i = value;
    cs->count++;
}

void const_define_float(ConstState* cs, const char* name, float value) {
    if (!cs || !name) return;
    if (cs->count >= MAX_CONSTANTS) return;
    strncpy(cs->entries[cs->count].name, name, CONST_NAME_MAX - 1);
    cs->entries[cs->count].name[CONST_NAME_MAX - 1] = '\0';
    cs->entries[cs->count].type = CONST_TYPE_FLOAT;
    cs->entries[cs->count].value.f = value;
    cs->count++;
}

int const_get_int(ConstState* cs, const char* name, int* out) {
    if (!cs || !name || !out) return -1;
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) {
            if (cs->entries[i].type != CONST_TYPE_INT) return -1;
            *out = cs->entries[i].value.i;
            return 0;
        }
    }
    return -1;
}

int const_get_float(ConstState* cs, const char* name, float* out) {
    if (!cs || !name || !out) return -1;
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) {
            if (cs->entries[i].type != CONST_TYPE_FLOAT) return -1;
            *out = cs->entries[i].value.f;
            return 0;
        }
    }
    return -1;
}

void const_list(ConstState* cs) {
    if (!cs) return;
    for (int i = 0; i < cs->count; i++) {
        if (cs->entries[i].type == CONST_TYPE_INT) {
            printf("  %s = %d (int)\n", cs->entries[i].name, cs->entries[i].value.i);
        } else {
            printf("  %s = %f (float)\n", cs->entries[i].name, cs->entries[i].value.f);
        }
    }
}

static ConstState state = {0};

ConstState* const_module_state(void) {
    return &state;
}

Module* const_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "const", &state, const_init, const_run, const_cleanup);
    }
    return &m;
}
