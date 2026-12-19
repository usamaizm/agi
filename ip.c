#include "ip.h"
#include <string.h>

static IPState ip_state = {0};

/* Strict dotted-quad: four decimal octets 0..255, no signs, spaces,
 * leading zeros, empty parts, or trailing junk. Nothing wraps. */
static int parse_ipv4_strict(const char* str, unsigned char out[4]) {
    if (!str || !out) return -1;
    const char* p = str;
    for (int part = 0; part < 4; part++) {
        if (*p < '0' || *p > '9') return -1;
        const char* start = p;
        int value = 0;
        int digits = 0;
        while (*p >= '0' && *p <= '9') {
            value = value * 10 + (*p - '0');
            if (value > 255) return -1;
            p++;
            if (++digits > 3) return -1;
        }
        if (digits > 1 && start[0] == '0') return -1;
        out[part] = (unsigned char)value;
        if (part < 3) {
            if (*p != '.') return -1;
            p++;
        } else if (*p != '\0') {
            return -1;
        }
    }
    return 0;
}

static int prefix_of_netmask(const unsigned char mask[4]) {
    int prefix = 0;
    int seen_zero = 0;
    for (int i = 0; i < 4; i++) {
        for (int bit = 7; bit >= 0; bit--) {
            if (mask[i] & (1u << bit)) {
                if (seen_zero) return -1; /* non-contiguous */
                prefix++;
            } else {
                seen_zero = 1;
            }
        }
    }
    return prefix;
}

void ip_init(void* state) {
    IPState* ip = (IPState*)state;
    if (ip) memset(ip, 0, sizeof(*ip));
}

void ip_run(void* state) {
    /* This module stores caller-supplied interface metadata only.
     * It does not inspect or change operating-system network interfaces. */
    (void)state;
}

void ip_cleanup(void* state) {
    IPState* ip = (IPState*)state;
    if (ip) memset(ip, 0, sizeof(*ip));
}

static int add_interface_exact(IPState* ip, const char* address,
                               const char* netmask, int prefix_length,
                               IPType type, int up) {
    unsigned char addr[4];
    unsigned char mask[4] = {0, 0, 0, 0};
    if (!ip || parse_ipv4_strict(address, addr) != 0) return -1;
    if (type != IP_TYPE_UNKNOWN && type != IP_TYPE_IPV4) return -1;
    if (up != 0 && up != 1) return -1;
    if (prefix_length < -1 || prefix_length > 32) return -1;
    int have_mask = netmask && netmask[0];
    if (have_mask) {
        if (parse_ipv4_strict(netmask, mask) != 0) return -1;
        int derived = prefix_of_netmask(mask);
        if (derived < 0) return -1;
        if (prefix_length >= 0 && prefix_length != derived) return -1;
        prefix_length = derived;
    }
    if (ip->interface_count < 0 ||
        ip->interface_count >= IP_MAX_INTERFACES)
        return -1;
    for (int i = 0; i < ip->interface_count; i++)
        if (strcmp(ip->interfaces[i].address, address) == 0) return -1;
    IPInterface* iface = &ip->interfaces[ip->interface_count];
    memset(iface, 0, sizeof(*iface));
    memcpy(iface->address, address, strlen(address) + 1);
    if (have_mask) memcpy(iface->netmask, netmask, strlen(netmask) + 1);
    iface->prefix_length = prefix_length;
    iface->type = type;
    iface->up = up;
    return ip->interface_count++;
}

int ip_add_interface(IPState* ip, const char* address, const char* netmask, IPType type) {
    /* No invented default netmask and no invented up claim:
     * unreported stays unreported (empty netmask, prefix -1, up 0). */
    return add_interface_exact(ip, address, netmask, -1, type, 0);
}

int ip_set_gateway(IPState* ip, const char* gateway) {
    unsigned char parsed[4];
    if (!ip || parse_ipv4_strict(gateway, parsed) != 0) return -1;
    memset(ip->default_gateway, 0, sizeof(ip->default_gateway));
    memcpy(ip->default_gateway, gateway, strlen(gateway) + 1);
    return 0;
}

const char* ip_get_address(IPState* ip, int interface_index) {
    if (!ip || interface_index < 0 || interface_index >= ip->interface_count) return NULL;
    return ip->interfaces[interface_index].address;
}

static int valid_field(const char* field, int allow_empty) {
    size_t len = 0;
    while (len < IP_ADDR_LEN && field[len]) len++;
    if (len == IP_ADDR_LEN) return 0;
    if (len == 0 && !allow_empty) return 0;
    for (size_t i = len + 1; i < IP_ADDR_LEN; i++)
        if (field[i]) return 0;
    return 1;
}

int ip_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IPInterfaceMsg)) {
        return -1;
    }
    IPInterfaceMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_field(payload.address, 0) ||
        !valid_field(payload.netmask, 1))
        return -1;
    return add_interface_exact(&ip_state, payload.address, payload.netmask,
                               payload.prefix_length, (IPType)payload.type,
                               payload.up) < 0 ? -1 : 0;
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
