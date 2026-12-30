/*
 * names.c — recorded name/value entries, exact. Duplicates
 * reject instead of shadowing; over-long names reject instead
 * of truncating into a collision.
 */
#include "names.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>

static NamesState names_state = {0};

void names_init(void* state) {
    NamesState* ns = (NamesState*)state;
    if (!ns) return;
    memset(ns, 0, sizeof(NamesState));
    ns->last_found = -1;
}

void names_run(void* state) {
    (void)state;
}

void names_cleanup(void* state) {
    (void)state;
}

int names_add(NamesState* ns, const char* name, int value) {
    if (!ns || !name || !name[0] ||
        strlen(name) >= sizeof(ns->entries[0].name) ||
        ns->count >= NAMES_MAX) {
        return -1;
    }
    for (int i = 0; i < ns->count; i++) {
        if (strcmp(ns->entries[i].name, name) == 0) return -1;
    }
    NameEntry* entry = &ns->entries[ns->count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->name, name, sizeof(entry->name));
    entry->value = value;
    ns->count++;
    return 0;
}

int names_find(NamesState* ns, const char* name) {
    if (!ns || !name || !name[0]) return -1;
    for (int i = 0; i < ns->count && i < NAMES_MAX; i++) {
        if (strcmp(ns->entries[i].name, name) == 0) {
            ns->last_found = i;
            return ns->entries[i].value;
        }
    }
    ns->last_found = -1;
    return -1;
}

int names_remove(NamesState* ns, const char* name) {
    if (!ns || !name || !name[0]) return -1;
    for (int i = 0; i < ns->count && i < NAMES_MAX; i++) {
        if (strcmp(ns->entries[i].name, name) == 0) {
            if (i < ns->count - 1) {
                memmove(&ns->entries[i], &ns->entries[i + 1],
                        (size_t)(ns->count - i - 1) *
                            sizeof(NameEntry));
            }
            ns->count--;
            memset(&ns->entries[ns->count], 0, sizeof(NameEntry));
            ns->last_found = -1;
            return 0;
        }
    }
    return -1;
}

void names_list(NamesState* ns, char* out, int max) {
    if (!ns || !out || max <= 0) return;
    out[0] = '\0';
    int pos = 0;
    for (int i = 0; i < ns->count && i < NAMES_MAX; i++) {
        if (pos >= max - 1) break;
        int written = snprintf(out + pos, (size_t)(max - pos),
                               "%s=%d\n", ns->entries[i].name,
                               ns->entries[i].value);
        if (written < 0) break;
        if (written >= max - pos) {
            pos = max - 1;
            break;
        }
        pos += written;
    }
    out[pos] = '\0';
}

static int names_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int names_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NamesMsg)) {
        return -1;
    }
    NamesMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!names_padded_field(payload.name, sizeof(payload.name))) {
        return -1;
    }
    return names_add(&names_state, payload.name, payload.value);
}

NamesState* names_module_state(void) {
    return &names_state;
}

Module* names_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "names", &names_state, names_init,
                      names_run, names_cleanup);
    }
    return &m;
}
