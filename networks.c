#include "networks.h"
#include <string.h>
#include <time.h>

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

int networks_add(NetworksState* ns, const char* name, int type) {
    if (!ns || !name || ns->entry_count >= MAX_NETWORK_ENTRIES) return -1;
    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) return -1;
    }
    NetworkEntry* entry = &ns->network_entries[ns->entry_count++];
    memset(entry, 0, sizeof(*entry));
    strncpy(entry->name, name, NETWORK_NAME_MAX - 1);
    entry->type = type;
    return 0;
}

int networks_remove(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;
    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) {
            for (int j = i; j < ns->entry_count - 1; j++)
                ns->network_entries[j] = ns->network_entries[j + 1];
            ns->entry_count--;
            memset(&ns->network_entries[ns->entry_count], 0, sizeof(NetworkEntry));
            return 0;
        }
    }
    return -1;
}

int networks_connect(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
}

int networks_disconnect(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
}

int networks_send(NetworksState* ns, const char* name, const void* data, int size) {
    (void)name; (void)data; (void)size;
    if (!ns) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
}

int networks_get_status(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;
    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) return 0;
    }
    return -1;
}

int networks_scan_all(NetworksState* ns) {
    if (!ns) return -1;
    return NETWORKS_ERR_UNSUPPORTED;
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
