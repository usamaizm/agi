#include "enum.h"
#include <string.h>
#include <stdio.h>
#include "context.h"



void enum_init(void* state) {
    EnumState* es = (EnumState*)state;
    es->count = 0;
    es->last_lookup = -1;
    for (int i = 0; i < ENUM_MAX_ENTRIES; i++) {
        es->entries[i].name[0] = '\0';
        es->entries[i].value = 0;
    }
}

void enum_run(void* state) {
    EnumState* es = (EnumState*)state;
    if (!es) return;
    if (es->count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void enum_cleanup(void* state) {
    (void)state;
}

void enum_register(EnumState* es, const char* name, int value) {
    if (!es || !name) return;
    if (es->count >= ENUM_MAX_ENTRIES) return;
    strncpy(es->entries[es->count].name, name, ENUM_NAME_MAX - 1);
    es->entries[es->count].name[ENUM_NAME_MAX - 1] = '\0';
    es->entries[es->count].value = value;
    es->count++;
}

int enum_lookup(EnumState* es, const char* name) {
    if (!es || !name) return -1;
    for (int i = 0; i < es->count; i++) {
        if (strcmp(es->entries[i].name, name) == 0) {
            es->last_lookup = i;
            return es->entries[i].value;
        }
    }
    return -1;
}

int enum_reverse(EnumState* es, int value, char* out, int max) {
    if (!es || !out) return -1;
    for (int i = 0; i < es->count; i++) {
        if (es->entries[i].value == value) {
            strncpy(out, es->entries[i].name, max - 1);
            out[max - 1] = '\0';
            return 0;
        }
    }
    return -1;
}

int enum_count(EnumState* es) {
    return es ? es->count : -1;
}

static EnumState enum_state = {0};

EnumState* enum_module_state(void) {
    return &enum_state;
}

Module* enum_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "enum", &enum_state, enum_init, enum_run, enum_cleanup);
    }
    return &m;
}
