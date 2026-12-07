#ifndef IPV6_H
#define IPV6_H

#include "module.h"
#include "ip.h"

#define IPV6_ERR_UNSUPPORTED (-2) /* No interface address configuration adapter. */
#define IPV6_ADDR_OCTETS 8

typedef struct {
    unsigned short octet[IPV6_ADDR_OCTETS];
} IPv6Address;

typedef struct {
    IPState ip;
    IPv6Address address;
    IPv6Address gateway;
    int link_local;
} IPv6State;

void ipv6_init(void* state);
void ipv6_run(void* state);
void ipv6_cleanup(void* state);

int ipv6_parse(IPv6State* s, const char* str, IPv6Address* addr);
const char* ipv6_to_string(IPv6State* s, const IPv6Address* addr);
int ipv6_configure(IPv6State* s, const char* address, const char* gateway);
/* Returns IPV6_ERR_UNSUPPORTED; no interface configuration is performed. */
int ipv6_generate_link_local(IPv6State* s, const char* mac);

IPv6State* ipv6_module_state(void);
Module* ipv6_module(void);

#endif