#include "names.h"
#include <stdio.h>
#include <string.h>
#include "context.h"

void names_init(void* state) {
    NamesState* ns = (NamesState*)state;
    ns->count = 0;
    ns->last_found = -1;
}

void names_run(void* state) {
    NamesState* ns = (NamesState*)state;
    if (!ns) return;
    if (ns->count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void names_cleanup(void* state) {
    (void)state;
}

int names_add(NamesState* ns, const char* name, int value) {
    if (!ns || !name) return -1;
    if (ns->count >= NAMES_MAX) return -1;
    size_t len = strlen(name);
    if (len >= sizeof(ns->entries[ns->count].name)) len = sizeof(ns->entries[ns->count].name) - 1;
    memcpy(ns->entries[ns->count].name, name, len);
    ns->entries[ns->count].name[len] = '\0';
    ns->entries[ns->count].value = value;
    ns->count++;
    return 0;
}

int names_find(NamesState* ns, const char* name) {
    if (!ns || !name) return -1;
    for (int i = 0; i < ns->count; i++) {
        if (strcmp(ns->entries[i].name, name) == 0) {
            ns->last_found = i;
            return ns->entries[i].value;
        }
    }
    ns->last_found = -1;
    return -1;
}

int names_remove(NamesState* ns, const char* name) {
    if (!ns || !name) return -1;
    for (int i = 0; i < ns->count; i++) {
        if (strcmp(ns->entries[i].name, name) == 0) {
            if (i < ns->count - 1) {
                memmove(&ns->entries[i], &ns->entries[i + 1], (ns->count - i - 1) * sizeof(NameEntry));
            }
            ns->count--;
            return 0;
        }
    }
    return -1;
}

void names_list(NamesState* ns, char* out, int max) {
    if (!ns || !out || max <= 0) return;
    int pos = 0;
    for (int i = 0; i < ns->count && pos < max - 1; i++) {
        int remaining = max - 1 - pos;
        int written = snprintf(out + pos, remaining, "%s=%d\n", ns->entries[i].name, ns->entries[i].value);
        if (written < 0) break;
        pos += written;
        if (pos >= max - 1) {
            out[max - 1] = '\0';
            return;
        }
    }
    out[pos] = '\0';
}

static NamesState names_state = {0};

NamesState* names_module_state(void) {
    return &names_state;
}

Module* names_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "names", &names_state, names_init, names_run, names_cleanup);
    }
    return &m;
}
