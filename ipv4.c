#include "ipv4.h"
#include <stdio.h>
#include <string.h>

static IPv4State ipv4_state = {0};

void ipv4_init(void* state) {
    IPv4State* s = (IPv4State*)state;
    ip_init(&s->ip);
    s->dhcp_enabled = 0;
}

void ipv4_run(void* state) {
    IPv4State* s = (IPv4State*)state;
    ip_run(&s->ip);
}

void ipv4_cleanup(void* state) {
    IPv4State* s = (IPv4State*)state;
    ip_cleanup(&s->ip);
}

int ipv4_parse(IPv4State* s, const char* str, IPv4Address* addr) {
    (void)s;
    if (!str || !addr) return -1;
    unsigned int a, b, c, d;
    if (sscanf(str, "%u.%u.%u.%u", &a, &b, &c, &d) == 4) {
        addr->octet[0] = (unsigned char)(a & 0xFF);
        addr->octet[1] = (unsigned char)(b & 0xFF);
        addr->octet[2] = (unsigned char)(c & 0xFF);
        addr->octet[3] = (unsigned char)(d & 0xFF);
        return 0;
    }
    return -1;
}

const char* ipv4_to_string(IPv4State* s, const IPv4Address* addr) {
    static char str[32];
    (void)s;
    if (!addr) return NULL;
    snprintf(str, 32, "%u.%u.%u.%u", 
             addr->octet[0], addr->octet[1], addr->octet[2], addr->octet[3]);
    return str;
}

int ipv4_configure(IPv4State* s, const char* address, const char* netmask, const char* gateway) {
    if (!s || !address) return -1;
    if (ipv4_parse(s, address, &s->address) != 0) return -1;
    if (netmask) ipv4_parse(s, netmask, &s->netmask);
    if (gateway) ipv4_parse(s, gateway, &s->gateway);
    return 0;
}

int ipv4_dhcp_request(IPv4State* s) {
    if (!s) return -1;
    s->dhcp_enabled = 1;
    return 0;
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