#include "networks.h"
#include <string.h>

static NetworksState state = {0};

void networks_init(void* state_ptr) {
    NetworksState* ns = (NetworksState*)state_ptr;
    if (ns) memset(ns, 0, sizeof(*ns));
}

void networks_run(void* state_ptr) {
    /* This module stores local network profiles only; no discovery,
     * connection, traffic, or byte counters are simulated. */
    (void)state_ptr;
}

void networks_cleanup(void* state_ptr) {
    NetworksState* ns = (NetworksState*)state_ptr;
    if (ns) memset(ns, 0, sizeof(*ns));
}

static int valid_name(const char* name) {
    return name && name[0] && strlen(name) < NETWORK_NAME_MAX;
}

static void recount_active(NetworksState* ns) {
    int active = 0;
    for (int i = 0; i < ns->entry_count; i++)
        if (ns->network_entries[i].connected) active++;
    ns->active_count = active;
}

int networks_add(NetworksState* ns, const char* name, int type) {
    if (!ns || !valid_name(name) || type < 0 ||
        ns->entry_count < 0 || ns->entry_count >= MAX_NETWORK_ENTRIES)
        return -1;
    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) return -1;
    }
    NetworkEntry* entry = &ns->network_entries[ns->entry_count++];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->name, name, strlen(name) + 1);
    entry->type = type;
    recount_active(ns);
    return 0;
}

int networks_remove(NetworksState* ns, const char* name) {
    if (!ns || !valid_name(name)) return -1;
    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) {
            for (int j = i; j < ns->entry_count - 1; j++)
                ns->network_entries[j] = ns->network_entries[j + 1];
            ns->entry_count--;
            memset(&ns->network_entries[ns->entry_count], 0, sizeof(NetworkEntry));
            recount_active(ns);
            return 0;
        }
    }
    return -1;
}

int networks_connect(NetworksState* ns, const char* name) {
    if (!ns || !valid_name(name)) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
}

int networks_disconnect(NetworksState* ns, const char* name) {
    if (!ns || !valid_name(name)) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
}

int networks_send(NetworksState* ns, const char* name, const void* data, int size) {
    if (!ns || !valid_name(name) || size < 0 || (size > 0 && !data)) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
}

int networks_get_status(NetworksState* ns, const char* name) {
    if (!ns || !valid_name(name)) return -1;
    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0)
            return ns->network_entries[i].status;
    }
    return -1;
}

int networks_scan_all(NetworksState* ns) {
    if (!ns) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
}

int networks_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NetworksProfileMsg)) {
        return -1;
    }
    NetworksProfileMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    size_t len = 0;
    while (len < NETWORK_NAME_MAX && payload.name[len]) len++;
    if (len == 0 || len == NETWORK_NAME_MAX) return -1;
    for (size_t i = len + 1; i < NETWORK_NAME_MAX; i++)
        if (payload.name[i]) return -1;
    return networks_add(&state, payload.name, payload.type);
}

NetworksState* networks_module_state(void) {
    return &state;
}

Module* networks_module(void) {
    static Module m = {0};
    if (!m.name[0])
        module_create(&m, "networks", &state, networks_init, networks_run, networks_cleanup);
    return &m;
}
