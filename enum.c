#include "enum.h"
#include "memory_safety.h"
#include <string.h>

static EnumState enum_state = {0};

static int enum_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int enum_count_valid(const EnumState* es) {
    return es->count >= 0 && es->count <= ENUM_MAX_ENTRIES;
}

void enum_init(void* state) {
    EnumState* es = (EnumState*)state;
    if (!es) return;
    memset(es, 0, sizeof(EnumState));
    es->last_lookup = -1;
}

void enum_run(void* state) {
    (void)state;
}

void enum_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(EnumState));
}

void enum_register(EnumState* es, const char* name, int value) {
    if (!es || !name || name[0] == '\0' ||
        strlen(name) >= ENUM_NAME_MAX ||
        !enum_count_valid(es) ||
        es->count >= ENUM_MAX_ENTRIES) {
        return;
    }
    for (int i = 0; i < es->count; i++) {
        if (strcmp(es->entries[i].name, name) == 0) return;
    }
    EnumEntry* e = &es->entries[es->count];
    memset(e, 0, sizeof(*e));
    safe_strcpy(e->name, name, sizeof(e->name));
    e->value = value;
    es->count++;
}

int enum_lookup(EnumState* es, const char* name) {
    if (!es || !name || !enum_count_valid(es)) return -1;
    for (int i = 0; i < es->count; i++) {
        if (strcmp(es->entries[i].name, name) == 0) {
            es->last_lookup = i;
            return es->entries[i].value;
        }
    }
    es->last_lookup = -1;
    return -1;
}

int enum_reverse(EnumState* es, int value, char* out, int max) {
    if (!es || !out || max <= 0 || !enum_count_valid(es)) return -1;
    for (int i = 0; i < es->count; i++) {
        if (es->entries[i].value == value) {
            if (strlen(es->entries[i].name) >= (size_t)max) return -1;
            safe_strcpy(out, es->entries[i].name, (size_t)max);
            return 0;
        }
    }
    return -1;
}

int enum_count(EnumState* es) {
    return es ? es->count : -1;
}

int enum_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(EnumReportMsg)) {
        return -1;
    }
    EnumReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!enum_padded_field(payload.name, sizeof(payload.name)) ||
        !enum_count_valid(&enum_state) ||
        enum_state.count >= ENUM_MAX_ENTRIES) {
        return -1;
    }
    for (int i = 0; i < enum_state.count; i++) {
        if (strcmp(enum_state.entries[i].name, payload.name) == 0) {
            return -1;
        }
    }
    EnumEntry* e = &enum_state.entries[enum_state.count];
    memset(e, 0, sizeof(*e));
    safe_strcpy(e->name, payload.name, sizeof(e->name));
    e->value = payload.value;
    enum_state.count++;
    return 0;
}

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
