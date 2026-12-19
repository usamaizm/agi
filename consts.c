#include "consts.h"

#include <math.h>
#include <string.h>

static ConstsState consts_state = {0};

static int consts_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int consts_count_valid(const ConstsState* cs) {
    return cs->count >= 0 && cs->count <= MAX_CONSTANTS;
}

void consts_init(void* state) {
    ConstsState* cs = (ConstsState*)state;
    if (!cs) return;
    memset(cs, 0, sizeof(ConstsState));
}

void consts_run(void* state) {
    /* Ticking defines nothing. */
    (void)state;
}

void consts_cleanup(void* state) {
    consts_init(state);
}

static void consts_define(ConstsState* cs, const char* name, int type,
                          int value_int, float value_float) {
    if (!cs || !name || !name[0] ||
        strlen(name) >= CONSTS_NAME_MAX ||
        !consts_count_valid(cs) || cs->count >= MAX_CONSTANTS ||
        (type == CONSTS_TYPE_FLOAT && !isfinite(value_float))) {
        return; /* never truncates into a collision */
    }
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) {
            return; /* duplicate */
        }
    }
    Constant* entry = &cs->entries[cs->count];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->name, name, strlen(name) + 1);
    entry->type = type;
    if (type == CONSTS_TYPE_INT) {
        entry->value.i = value_int;
    } else {
        entry->value.f = value_float;
    }
    cs->count++;
}

void consts_define_int(ConstsState* cs, const char* name, int value) {
    consts_define(cs, name, CONSTS_TYPE_INT, value, 0.0f);
}

void consts_define_float(ConstsState* cs, const char* name, float value) {
    consts_define(cs, name, CONSTS_TYPE_FLOAT, 0, value);
}

int consts_get_int(ConstsState* cs, const char* name, int* out) {
    if (!cs || !name || !out || !consts_count_valid(cs)) return -1;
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
    if (!cs || !name || !out || !consts_count_valid(cs)) return -1;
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
    /* Listing prints nothing; state is read via the getters. */
    (void)cs;
}

int consts_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ConstsReportMsg)) {
        return -1;
    }
    ConstsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!consts_padded(payload.name, sizeof(payload.name)) ||
        (payload.type != CONSTS_TYPE_INT &&
         payload.type != CONSTS_TYPE_FLOAT) ||
        (payload.type == CONSTS_TYPE_INT &&
         payload.value_float != 0.0f) ||
        (payload.type == CONSTS_TYPE_FLOAT &&
         (payload.value_int != 0 || !isfinite(payload.value_float))) ||
        !consts_count_valid(&consts_state) ||
        consts_state.count >= MAX_CONSTANTS) {
        return -1;
    }
    for (int i = 0; i < consts_state.count; i++) {
        if (strcmp(consts_state.entries[i].name, payload.name) == 0) {
            return -1; /* duplicate */
        }
    }
    Constant* entry = &consts_state.entries[consts_state.count];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->name, payload.name, sizeof(entry->name));
    entry->type = payload.type;
    if (payload.type == CONSTS_TYPE_INT) {
        entry->value.i = payload.value_int;
    } else {
        entry->value.f = payload.value_float;
    }
    consts_state.count++;
    return 0;
}

ConstsState* consts_module_state(void) {
    return &consts_state;
}

Module* consts_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "consts", &consts_state, consts_init,
                      consts_run, consts_cleanup);
    }
    return &m;
}
