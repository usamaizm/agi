#include "compounds.h"
#include <string.h>
#include "context.h"



void compounds_init(void* state) {
    CompoundsState* cs = (CompoundsState*)state;
    memset(cs, 0, sizeof(CompoundsState));
}

void compounds_run(void* state) {
    CompoundsState* cs = (CompoundsState*)state;
    if (!cs) return;
    if (cs->count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void compounds_cleanup(void* state) {
    (void)state;
}

static int find_index(CompoundsState* cs, const char* name) {
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->table[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int compounds_add(CompoundsState* cs, const char* name, int val) {
    if (!cs || !name) return -1;
    int idx = find_index(cs, name);
    if (idx < 0) {
        if (cs->count >= MAX_COMPOUNDS) return -1;
        idx = cs->count;
        cs->count++;
    }
    strncpy(cs->table[idx].name, name, sizeof(cs->table[idx].name) - 1);
    cs->table[idx].name[sizeof(cs->table[idx].name) - 1] = '\0';
    cs->table[idx].compound = compound_make_int(NULL, val);
    cs->last_access = idx;
    return 0;
}

int compounds_add_float(CompoundsState* cs, const char* name, float val) {
    if (!cs || !name) return -1;
    int idx = find_index(cs, name);
    if (idx < 0) {
        if (cs->count >= MAX_COMPOUNDS) return -1;
        idx = cs->count;
        cs->count++;
    }
    strncpy(cs->table[idx].name, name, sizeof(cs->table[idx].name) - 1);
    cs->table[idx].name[sizeof(cs->table[idx].name) - 1] = '\0';
    cs->table[idx].compound = compound_make_float(NULL, val);
    cs->last_access = idx;
    return 0;
}

int compounds_add_str(CompoundsState* cs, const char* name, const char* str) {
    if (!cs || !name) return -1;
    int idx = find_index(cs, name);
    if (idx < 0) {
        if (cs->count >= MAX_COMPOUNDS) return -1;
        idx = cs->count;
        cs->count++;
    }
    strncpy(cs->table[idx].name, name, sizeof(cs->table[idx].name) - 1);
    cs->table[idx].name[sizeof(cs->table[idx].name) - 1] = '\0';
    cs->table[idx].compound = compound_make_str(NULL, str);
    cs->last_access = idx;
    return 0;
}

Compound* compounds_get(CompoundsState* cs, const char* name) {
    if (!cs || !name) return NULL;
    int idx = find_index(cs, name);
    if (idx < 0) return NULL;
    cs->last_access = idx;
    return &cs->table[idx].compound;
}

int compounds_remove(CompoundsState* cs, const char* name) {
    if (!cs || !name) return -1;
    int idx = find_index(cs, name);
    if (idx < 0) return -1;
    for (int i = idx; i < cs->count - 1; i++) {
        cs->table[i] = cs->table[i + 1];
    }
    cs->count--;
    return 0;
}

void compounds_clear(CompoundsState* cs) {
    if (!cs) return;
    memset(cs->table, 0, sizeof(cs->table));
    cs->count = 0;
    cs->last_access = 0;
}

static CompoundsState state = {0};

CompoundsState* compounds_module_state(void) {
    return &state;
}

Module* compounds_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compounds", &state, compounds_init, compounds_run, compounds_cleanup);
    }
    return &m;
}
