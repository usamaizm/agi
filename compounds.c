#include "compounds.h"

#include <math.h>
#include <string.h>

static CompoundsState state = {0};

static int compounds_padded(const char* field, size_t size,
                            int nonempty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size) return 0;
    if (nonempty && i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int compounds_count_valid(const CompoundsState* cs) {
    return cs->count >= 0 && cs->count <= MAX_COMPOUNDS;
}

void compounds_init(void* state_) {
    CompoundsState* cs = (CompoundsState*)state_;
    if (!cs) return;
    memset(cs, 0, sizeof(CompoundsState));
    cs->last_access = -1;
}

void compounds_run(void* state_) {
    /* Ticking compounds nothing. */
    (void)state_;
}

void compounds_cleanup(void* state_) {
    compounds_init(state_);
}

static int find_index(CompoundsState* cs, const char* name) {
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->table[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int compounds_add_compound(CompoundsState* cs, const char* name,
                                  Compound compound) {
    if (!cs || !name || !name[0] ||
        strlen(name) >= COMPOUNDS_NAME_MAX ||
        compound.type == COMPOUND_NONE ||
        !compounds_count_valid(cs)) {
        return -1; /* never truncates into a collision */
    }
    int idx = find_index(cs, name);
    if (idx < 0) {
        if (cs->count >= MAX_COMPOUNDS) return -1;
        idx = cs->count;
        cs->count++;
    }
    memset(&cs->table[idx], 0, sizeof(cs->table[idx]));
    memcpy(cs->table[idx].name, name, strlen(name) + 1);
    cs->table[idx].compound = compound;
    cs->last_access = idx;
    return 0;
}

int compounds_add(CompoundsState* cs, const char* name, int val) {
    return compounds_add_compound(cs, name,
                                  compound_make_int(NULL, val));
}

int compounds_add_float(CompoundsState* cs, const char* name, float val) {
    if (!isfinite(val)) return -1;
    return compounds_add_compound(cs, name,
                                  compound_make_float(NULL, val));
}

int compounds_add_str(CompoundsState* cs, const char* name,
                      const char* str) {
    if (!str || !str[0] || strlen(str) >= COMPOUND_STR_MAX) {
        return -1;
    }
    return compounds_add_compound(cs, name,
                                  compound_make_str(NULL, str));
}

Compound* compounds_get(CompoundsState* cs, const char* name) {
    if (!cs || !name || !name[0] ||
        strlen(name) >= COMPOUNDS_NAME_MAX ||
        !compounds_count_valid(cs)) {
        return NULL;
    }
    int idx = find_index(cs, name);
    if (idx < 0) return NULL;
    cs->last_access = idx;
    return &cs->table[idx].compound;
}

int compounds_remove(CompoundsState* cs, const char* name) {
    if (!cs || !name || !name[0] ||
        strlen(name) >= COMPOUNDS_NAME_MAX ||
        !compounds_count_valid(cs)) {
        return -1;
    }
    int idx = find_index(cs, name);
    if (idx < 0) return -1;
    for (int i = idx; i < cs->count - 1; i++) {
        cs->table[i] = cs->table[i + 1];
    }
    cs->count--;
    memset(&cs->table[cs->count], 0, sizeof(cs->table[cs->count]));
    if (cs->last_access == idx) {
        cs->last_access = -1;
    } else if (cs->last_access > idx) {
        cs->last_access--;
    }
    return 0;
}

void compounds_clear(CompoundsState* cs) {
    if (!cs) return;
    memset(cs->table, 0, sizeof(cs->table));
    cs->count = 0;
    cs->last_access = -1;
}

int compounds_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CompoundsReportMsg)) {
        return -1;
    }
    CompoundsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!compounds_padded(payload.name, sizeof(payload.name), 1) ||
        (payload.type != COMPOUND_INT &&
         payload.type != COMPOUND_FLOAT &&
         payload.type != COMPOUND_STR) ||
        (payload.type == COMPOUND_INT &&
         (payload.value_float != 0.0f ||
          payload.value_str[0] != '\0' ||
          !compounds_padded(payload.value_str,
                            sizeof(payload.value_str), 0))) ||
        (payload.type == COMPOUND_FLOAT &&
         (payload.value_int != 0 || !isfinite(payload.value_float) ||
          payload.value_str[0] != '\0' ||
          !compounds_padded(payload.value_str,
                            sizeof(payload.value_str), 0))) ||
        (payload.type == COMPOUND_STR &&
         (payload.value_int != 0 || payload.value_float != 0.0f ||
          !compounds_padded(payload.value_str,
                            sizeof(payload.value_str), 1))) ||
        !compounds_count_valid(&state) ||
        state.count >= MAX_COMPOUNDS) {
        return -1;
    }
    if (find_index(&state, payload.name) >= 0) {
        return -1; /* duplicate */
    }
    Compound c;
    memset(&c, 0, sizeof(c));
    c.type = (CompoundType)payload.type;
    if (payload.type == COMPOUND_INT) {
        c.data.i = payload.value_int;
    } else if (payload.type == COMPOUND_FLOAT) {
        c.data.f = payload.value_float;
    } else {
        memcpy(c.data.s, payload.value_str, sizeof(c.data.s));
    }
    int idx = state.count;
    memset(&state.table[idx], 0, sizeof(state.table[idx]));
    memcpy(state.table[idx].name, payload.name,
           sizeof(state.table[idx].name));
    state.table[idx].compound = c;
    state.count++;
    state.last_access = idx;
    return 0;
}

CompoundsState* compounds_module_state(void) {
    return &state;
}

Module* compounds_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compounds", &state, compounds_init,
                      compounds_run, compounds_cleanup);
    }
    return &m;
}
