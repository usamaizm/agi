#ifndef IPV4_H
#define IPV4_H

#include "module.h"
#include "ip.h"

#define IPV4_ERR_UNSUPPORTED (-2) /* No DHCP client is implemented. */
#define IPV4_ADDR_OCTETS 4

typedef struct {
    unsigned char octet[IPV4_ADDR_OCTETS];
} IPv4Address;

typedef struct {
    IPState ip;
    IPv4Address address;
    IPv4Address netmask;
    IPv4Address gateway;
    int dhcp_enabled;
} IPv4State;

void ipv4_init(void* state);
void ipv4_run(void* state);
void ipv4_cleanup(void* state);

int ipv4_parse(IPv4State* s, const char* str, IPv4Address* addr);
const char* ipv4_to_string(IPv4State* s, const IPv4Address* addr);
int ipv4_configure(IPv4State* s, const char* address, const char* netmask, const char* gateway);
/* Returns IPV4_ERR_UNSUPPORTED; this module does not perform DHCP. */
int ipv4_dhcp_request(IPv4State* s);

IPv4State* ipv4_module_state(void);
Module* ipv4_module(void);

#endif