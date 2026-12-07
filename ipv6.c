#include "ipv6.h"
#include <stdio.h>
#include <string.h>

static IPv6State ipv6_state = {0};

void ipv6_init(void* state) {
    IPv6State* s = (IPv6State*)state;
    ip_init(&s->ip);
    s->link_local = 0;
}

void ipv6_run(void* state) {
    IPv6State* s = (IPv6State*)state;
    ip_run(&s->ip);
}

void ipv6_cleanup(void* state) {
    IPv6State* s = (IPv6State*)state;
    ip_cleanup(&s->ip);
}

int ipv6_parse(IPv6State* s, const char* str, IPv6Address* addr) {
    (void)s;
    if (!str || !addr) return -1;
    unsigned int h[8];
    if (sscanf(str, "%x:%x:%x:%x:%x:%x:%x:%x", 
              &h[0], &h[1], &h[2], &h[3], 
              &h[4], &h[5], &h[6], &h[7]) == 8) {
        for (int i = 0; i < 8; i++) {
            addr->octet[i] = (unsigned short)(h[i] & 0xFFFF);
        }
        return 0;
    }
    return -1;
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

int ipv6_configure(IPv6State* s, const char* address, const char* gateway) {
    if (!s || !address) return -1;
    if (ipv6_parse(s, address, &s->address) != 0) return -1;
    if (gateway) ipv6_parse(s, gateway, &s->gateway);
    return 0;
}

int ipv6_generate_link_local(IPv6State* s, const char* mac) {
    (void)mac;
    if (!s) return -1;
    return IPV6_ERR_UNSUPPORTED;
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