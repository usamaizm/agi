#include "namespaces.h"
#include <string.h>

static NamespacesState state = {0};

void namespaces_init(void* state_ptr) {
    NamespacesState* ns = (NamespacesState*)state_ptr;
    if (!ns) return;
    memset(ns, 0, sizeof(NamespacesState));
}

void namespaces_run(void* state_ptr) {
    NamespacesState* ns = (NamespacesState*)state_ptr;
    if (!ns) return;
    ns->active_count = 0;
    for (int i = 0; i < ns->namespace_count; i++) {
        if (ns->entries[i].active) ns->active_count++;
    }
}

void namespaces_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int namespaces_add(NamespacesState* ns, const NamespaceDescriptor* descriptor) {
    if (!ns || !descriptor || ns->namespace_count >= NAMESPACES_MAX) return -1;
    for (int i = 0; i < ns->namespace_count; i++) {
        if (strcmp(ns->entries[i].name, descriptor->name) == 0) {
            ns->entries[i] = *descriptor;
            return i;
        }
    }
    ns->entries[ns->namespace_count] = *descriptor;
    return ns->namespace_count++;
}

const NamespaceDescriptor* namespaces_find(NamespacesState* ns, const char* name) {
    if (!ns || !name) return NULL;
    for (int i = 0; i < ns->namespace_count; i++) {
        if (strcmp(ns->entries[i].name, name) == 0) return &ns->entries[i];
    }
    return NULL;
}

int namespaces_count(NamespacesState* ns) {
    return ns ? ns->namespace_count : 0;
}

NamespacesState* namespaces_module_state(void) {
    return &state;
}

Module* namespaces_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "namespaces", &state, namespaces_init, namespaces_run, namespaces_cleanup);
    }
    return &m;
}
