#include "ipv6.h"
#include <stdio.h>
#include <string.h>

static IPv6State ipv6_state = {0};

/* Strict IPv6 text: eight 1-4 hex-digit groups, optionally with
 * one "::" compression (which must stand for at least one group).
 * No embedded IPv4, signs, spaces, or trailing junk; nothing wraps
 * past 0xffff. */
static int parse_ipv6_strict(const char* str, unsigned short out[8]) {
    if (!str || !str[0] || !out) return -1;
    unsigned short head[8] = {0};
    unsigned short tail[8] = {0};
    int head_count = 0;
    int tail_count = 0;
    int compressed = 0;
    const char* p = str;
    if (p[0] == ':' && p[1] == ':') {
        compressed = 1;
        p += 2;
        if (!*p) { memset(out, 0, 8 * sizeof(*out)); return 0; }
    } else if (p[0] == ':') {
        return -1;
    }
    while (*p) {
        unsigned int value = 0;
        int digits = 0;
        while ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') ||
               (*p >= 'A' && *p <= 'F')) {
            int digit = (*p <= '9') ? *p - '0'
                        : (*p <= 'F') ? *p - 'A' + 10 : *p - 'a' + 10;
            value = value * 16u + (unsigned int)digit;
            if (value > 0xffffu) return -1;
            p++;
            if (++digits > 4) return -1;
        }
        if (digits == 0) return -1;
        if (compressed) {
            if (tail_count >= 8) return -1;
            tail[tail_count++] = (unsigned short)value;
        } else {
            if (head_count >= 8) return -1;
            head[head_count++] = (unsigned short)value;
        }
        if (!*p) break;
        if (*p != ':') return -1;
        if (p[1] == ':') {
            if (compressed) return -1;
            compressed = 1;
            p += 2;
            if (!*p) break;
        } else {
            p++;
            if (!*p) return -1;
        }
    }
    if (compressed) {
        if (head_count + tail_count >= 8) return -1;
    } else if (head_count != 8) {
        return -1;
    }
    int idx = 0;
    for (int i = 0; i < head_count; i++) out[idx++] = head[i];
    while (idx < 8 - tail_count) out[idx++] = 0;
    for (int i = 0; i < tail_count; i++) out[idx++] = tail[i];
    return 0;
}

static int is_link_local(const unsigned short addr[8]) {
    return (addr[0] & 0xffc0u) == 0xfe80u;
}

void ipv6_init(void* state) {
    IPv6State* s = (IPv6State*)state;
    if (s) memset(s, 0, sizeof(*s));
}

void ipv6_run(void* state) {
    IPv6State* s = (IPv6State*)state;
    if (s) ip_run(&s->ip);
}

void ipv6_cleanup(void* state) {
    IPv6State* s = (IPv6State*)state;
    if (s) memset(s, 0, sizeof(*s));
}

int ipv6_parse(IPv6State* s, const char* str, IPv6Address* addr) {
    (void)s;
    if (!addr) return -1;
    unsigned short parsed[8];
    if (parse_ipv6_strict(str, parsed) != 0) return -1;
    memcpy(addr->octet, parsed, sizeof(parsed));
    return 0;
}

const char* ipv6_to_string(IPv6State* s, const IPv6Address* addr) {
    static char str[64];
    (void)s;
    if (!addr) return NULL;
    snprintf(str, 64, "%x:%x:%x:%x:%x:%x:%x:%x",
            addr->octet[0], addr->octet[1], addr->octet[2], addr->octet[3],
            addr->octet[4], addr->octet[5], addr->octet[6], addr->octet[7]);
    return str;
}

static int configure_exact(IPv6State* s, const char* address,
                           const char* gateway, int link_local,
                           int check_link_local) {
    IPv6Address addr, gw;
    memset(&gw, 0, sizeof(gw));
    if (!s || (link_local != 0 && link_local != 1)) return -1;
    if (ipv6_parse(s, address, &addr) != 0) return -1;
    if (gateway && gateway[0] && ipv6_parse(s, gateway, &gw) != 0)
        return -1;
    int derived = is_link_local(addr.octet);
    if (check_link_local && link_local != derived) return -1;
    s->address = addr;
    s->gateway = gw;
    s->link_local = derived;
    return 0;
}

int ipv6_configure(IPv6State* s, const char* address, const char* gateway) {
    return configure_exact(s, address, gateway, 0, 0);
}

int ipv6_generate_link_local(IPv6State* s, const char* mac) {
    (void)mac;
    if (!s) return -1;
    return IPV6_ERR_UNSUPPORTED;
}

static int valid_field(const char* field, int allow_empty) {
    size_t len = 0;
    while (len < 48 && field[len]) len++;
    if (len == 48) return 0;
    if (len == 0 && !allow_empty) return 0;
    for (size_t i = len + 1; i < 48; i++)
        if (field[i]) return 0;
    return 1;
}

int ipv6_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IPv6ConfigureMsg)) {
        return -1;
    }
    IPv6ConfigureMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_field(payload.address, 0) ||
        !valid_field(payload.gateway, 1))
        return -1;
    return configure_exact(&ipv6_state, payload.address, payload.gateway,
                           payload.link_local, 1);
}

IPv6State* ipv6_module_state(void) {
    return &ipv6_state;
}

Module* ipv6_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ipv6", &ipv6_state, ipv6_init, ipv6_run, ipv6_cleanup);
    }
    return &m;
}
