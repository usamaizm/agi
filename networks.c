#include "networks.h"
#include <time.h>
#include <string.h>

void networks_init(void* state) {
    NetworksState* ns = (NetworksState*)state;
    ns->entry_count = 0;
    ns->active_count = 0;
    ns->last_scan = time(NULL);
    memset(ns->network_entries, 0, sizeof(ns->network_entries));
}

void networks_run(void* state) {
    NetworksState* ns = (NetworksState*)state;

    if (time(NULL) - ns->last_scan > 30) {
        networks_scan_all(ns);
        ns->last_scan = time(NULL);
    }

    for (int i = 0; i < ns->entry_count; i++) {
        if (ns->network_entries[i].connected) {
            ns->network_entries[i].bytes_transferred += 64;
        }
    }
}

void networks_cleanup(void* state) {
    (void)state;
}

int networks_add(NetworksState* ns, const char* name, int type) {
    if (!ns || !name) return -1;
    if (ns->entry_count >= MAX_NETWORK_ENTRIES) return -1;

    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) return -1;
    }

    NetworkEntry* e = &ns->network_entries[ns->entry_count];
    strncpy(e->name, name, NETWORK_NAME_MAX - 1);
    e->name[NETWORK_NAME_MAX - 1] = '\0';
    e->type = type;
    e->status = 0;
    e->bytes_transferred = 0;
    e->connected = 0;
    ns->entry_count++;
    return 0;
}

int networks_remove(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;

    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) {
            if (ns->network_entries[i].connected) {
                ns->active_count--;
            }
            for (int j = i; j < ns->entry_count - 1; j++) {
                ns->network_entries[j] = ns->network_entries[j + 1];
            }
            ns->entry_count--;
            memset(&ns->network_entries[ns->entry_count], 0, sizeof(NetworkEntry));
            return 0;
        }
    }
    return -1;
}

int networks_connect(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;

    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) {
            if (ns->network_entries[i].connected) return 0;
            ns->network_entries[i].connected = 1;
            ns->network_entries[i].status = 1;
            ns->active_count++;
            return 0;
        }
    }
    return -1;
}

int networks_disconnect(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;

    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) {
            if (!ns->network_entries[i].connected) return 0;
            ns->network_entries[i].connected = 0;
            ns->network_entries[i].status = 0;
            ns->active_count--;
            return 0;
        }
    }
    return -1;
}

int networks_send(NetworksState* ns, const char* name, const void* data, int size) {
    if (!ns || !name || !data) return -1;

    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) {
            if (!ns->network_entries[i].connected) return -1;
            ns->network_entries[i].bytes_transferred += size;
            return 0;
        }
    }
    return -1;
}

int networks_get_status(NetworksState* ns, const char* name) {
    if (!ns || !name) return -1;

    for (int i = 0; i < ns->entry_count; i++) {
        if (strcmp(ns->network_entries[i].name, name) == 0) {
            return ns->network_entries[i].status;
        }
    }
    return -1;
}

void networks_scan_all(NetworksState* ns) {
    if (!ns) return;

    for (int i = 0; i < ns->entry_count; i++) {
        if (ns->network_entries[i].connected) {
            ns->network_entries[i].status = 1;
        }
    }
    ns->last_scan = time(NULL);
}

static NetworksState state = {0};

NetworksState* networks_module_state(void) {
    return &state;
}

Module* networks_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "networks", &state, networks_init, networks_run, networks_cleanup);
    }
    return &m;
}
