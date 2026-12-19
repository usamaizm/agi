#include "ipv4.h"
#include <stdio.h>
#include <string.h>

static IPv4State ipv4_state = {0};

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

void ipv4_init(void* state) {
    IPv4State* s = (IPv4State*)state;
    if (s) memset(s, 0, sizeof(*s));
}

void ipv4_run(void* state) {
    IPv4State* s = (IPv4State*)state;
    if (s) ip_run(&s->ip);
}

void ipv4_cleanup(void* state) {
    IPv4State* s = (IPv4State*)state;
    if (s) memset(s, 0, sizeof(*s));
}

int ipv4_parse(IPv4State* s, const char* str, IPv4Address* addr) {
    (void)s;
    if (!addr) return -1;
    unsigned char parsed[4];
    if (parse_ipv4_strict(str, parsed) != 0) return -1;
    memcpy(addr->octet, parsed, sizeof(parsed));
    return 0;
}

const char* ipv4_to_string(IPv4State* s, const IPv4Address* addr) {
    static char str[32];
    (void)s;
    if (!addr) return NULL;
    snprintf(str, 32, "%u.%u.%u.%u",
             addr->octet[0], addr->octet[1], addr->octet[2], addr->octet[3]);
    return str;
}

static int configure_exact(IPv4State* s, const char* address,
                           const char* netmask, const char* gateway,
                           int dhcp_enabled) {
    IPv4Address addr, mask, gw;
    memset(&mask, 0, sizeof(mask));
    memset(&gw, 0, sizeof(gw));
    if (!s || (dhcp_enabled != 0 && dhcp_enabled != 1)) return -1;
    if (ipv4_parse(s, address, &addr) != 0) return -1;
    if (netmask && netmask[0] && ipv4_parse(s, netmask, &mask) != 0)
        return -1;
    if (gateway && gateway[0] && ipv4_parse(s, gateway, &gw) != 0)
        return -1;
    /* All-or-nothing: state moves only once every field parsed. */
    s->address = addr;
    s->netmask = mask;
    s->gateway = gw;
    s->dhcp_enabled = dhcp_enabled;
    return 0;
}

int ipv4_configure(IPv4State* s, const char* address, const char* netmask, const char* gateway) {
    if (!s) return -1;
    return configure_exact(s, address, netmask, gateway, s->dhcp_enabled);
}

int ipv4_dhcp_request(IPv4State* s) {
    if (!s) return -1;
    return IPV4_ERR_UNSUPPORTED;
}

static int valid_field(const char* field, int allow_empty) {
    size_t len = 0;
    while (len < 16 && field[len]) len++;
    if (len == 16) return 0;
    if (len == 0 && !allow_empty) return 0;
    for (size_t i = len + 1; i < 16; i++)
        if (field[i]) return 0;
    return 1;
}

int ipv4_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IPv4ConfigureMsg)) {
        return -1;
    }
    IPv4ConfigureMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_field(payload.address, 0) ||
        !valid_field(payload.netmask, 1) ||
        !valid_field(payload.gateway, 1))
        return -1;
    return configure_exact(&ipv4_state, payload.address, payload.netmask,
                           payload.gateway, payload.dhcp_enabled);
}

IPv4State* ipv4_module_state(void) {
    return &ipv4_state;
}

Module* ipv4_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ipv4", &ipv4_state, ipv4_init, ipv4_run, ipv4_cleanup);
    }
    return &m;
}
