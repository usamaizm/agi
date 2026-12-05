#include "ip.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static IPState ip_state = {0};

void ip_init(void* state) {
    IPState* ip = (IPState*)state;
    ip->interface_count = 0;
    ip->default_gateway[0] = '\0';
}

void ip_run(void* state) {
    IPState* ip = (IPState*)state;
    SystemContext* ctx = agi_context();
    if (!ip || !ctx) return;
    for (int i = 0; i < ip->interface_count; i++) {
        if (ip->interfaces[i].up && rand() % 100 < 5) {
            ip->interfaces[i].up = 0;
        }
    }
    if (ip->interface_count > 0) emit_action(ctx, ACTION_REWARD, 0.02f, 0);
}

void ip_cleanup(void* state) {
    (void)state;
}

int ip_add_interface(IPState* ip, const char* address, const char* netmask, IPType type) {
    if (!ip || !address || ip->interface_count >= IP_MAX_INTERFACES) return -1;
    IPInterface* iface = &ip->interfaces[ip->interface_count++];
    strncpy(iface->address, address, IP_ADDR_LEN - 1);
    iface->address[IP_ADDR_LEN - 1] = '\0';
    strncpy(iface->netmask, netmask ? netmask : "255.255.255.0", IP_ADDR_LEN - 1);
    iface->netmask[IP_ADDR_LEN - 1] = '\0';
    iface->type = type;
    iface->up = 1;
    return ip->interface_count - 1;
}

int ip_set_gateway(IPState* ip, const char* gateway) {
    if (!ip || !gateway) return -1;
    strncpy(ip->default_gateway, gateway, IP_ADDR_LEN - 1);
    ip->default_gateway[IP_ADDR_LEN - 1] = '\0';
    return 0;
}

const char* ip_get_address(IPState* ip, int interface_index) {
    if (!ip || interface_index < 0 || interface_index >= ip->interface_count) return NULL;
    return ip->interfaces[interface_index].address;
}

IPState* ip_module_state(void) {
    return &ip_state;
}

Module* ip_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ip", &ip_state, ip_init, ip_run, ip_cleanup);
    }
    return &m;
}