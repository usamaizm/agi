#include "namespace.h"
#include <string.h>
#include "context.h"

static NamespaceState state = {0};

void namespace_init(void* state_ptr) {
    NamespaceState* ns = (NamespaceState*)state_ptr;
    if (!ns) return;
    memset(ns, 0, sizeof(NamespaceState));
}

void namespace_run(void* state_ptr) {
    NamespaceState* ns = (NamespaceState*)state_ptr;
    if (!ns) return;
    if (ns->initialized && ns->current.active) {
        context_add_reward(0.1f, 0);
    }
}

void namespace_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void namespace_define(NamespaceState* ns, const char* name, const char* parent) {
    if (!ns || !name) return;
    strncpy(ns->current.name, name, sizeof(ns->current.name) - 1);
    ns->current.name[sizeof(ns->current.name) - 1] = '\0';
    if (parent) {
        strncpy(ns->current.parent, parent, sizeof(ns->current.parent) - 1);
        ns->current.parent[sizeof(ns->current.parent) - 1] = '\0';
    }
    ns->current.active = 1;
    ns->initialized = 1;
}

void namespace_set_symbol_count(NamespaceState* ns, int symbol_count) {
    if (!ns) return;
    ns->current.symbol_count = symbol_count;
}

const NamespaceDescriptor* namespace_descriptor(NamespaceState* ns) {
    if (!ns || !ns->initialized) return NULL;
    return &ns->current;
}

NamespaceState* namespace_module_state(void) {
    return &state;
}

Module* namespace_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "namespace", &state, namespace_init, namespace_run, namespace_cleanup);
    }
    return &m;
}
