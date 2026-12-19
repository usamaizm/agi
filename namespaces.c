#include "namespaces.h"
#include <string.h>

static NamespacesState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int namespaces_field(const char* field, size_t size,
                            int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int namespaces_valid(const NamespaceDescriptor* d) {
    return d &&
           namespaces_field(d->name, sizeof(d->name), 0) &&
           namespaces_field(d->parent, sizeof(d->parent), 1) &&
           d->symbol_count >= 0 &&
           (d->active == 0 || d->active == 1);
}

static int namespaces_count_valid(const NamespacesState* ns) {
    return ns->namespace_count >= 0 &&
           ns->namespace_count <= NAMESPACES_MAX;
}

static void namespaces_recount(NamespacesState* ns) {
    ns->active_count = 0;
    for (int i = 0; i < ns->namespace_count; i++) {
        if (ns->entries[i].active) ns->active_count++;
    }
}

void namespaces_init(void* state_ptr) {
    NamespacesState* ns = (NamespacesState*)state_ptr;
    if (ns) memset(ns, 0, sizeof(*ns));
}

void namespaces_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and activates
     * nothing. */
    NamespacesState* ns = (NamespacesState*)state_ptr;
    if (ns && namespaces_count_valid(ns)) namespaces_recount(ns);
}

void namespaces_cleanup(void* state_ptr) {
    NamespacesState* ns = (NamespacesState*)state_ptr;
    if (ns) memset(ns, 0, sizeof(*ns));
}

int namespaces_add(NamespacesState* ns, const NamespaceDescriptor* descriptor) {
    if (!ns || !namespaces_valid(descriptor) ||
        !namespaces_count_valid(ns) ||
        ns->namespace_count >= NAMESPACES_MAX) {
        return -1;
    }
    for (int i = 0; i < ns->namespace_count; i++) {
        if (strcmp(ns->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    ns->entries[ns->namespace_count] = *descriptor;
    if (descriptor->active) ns->active_count++;
    return ns->namespace_count++;
}

const NamespaceDescriptor* namespaces_find(NamespacesState* ns, const char* name) {
    if (!ns || !name || !namespaces_count_valid(ns)) return NULL;
    for (int i = 0; i < ns->namespace_count; i++) {
        if (strcmp(ns->entries[i].name, name) == 0) return &ns->entries[i];
    }
    return NULL;
}

int namespaces_count(NamespacesState* ns) {
    return ns && namespaces_count_valid(ns) ? ns->namespace_count : 0;
}

int namespaces_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NamespaceReportMsg)) {
        return -1;
    }
    NamespaceReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    NamespaceDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.parent, payload.parent, sizeof(descriptor.parent));
    descriptor.symbol_count = payload.symbol_count;
    descriptor.active = payload.active;
    return namespaces_add(&state, &descriptor) < 0 ? -1 : 0;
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
