#ifndef IPV6_H
#define IPV6_H

#include "module.h"
#include "port.h"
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

/* Binary MSG_NOTIFY payload for ipv6_handle_message. Empty
 * gateway is unreported (recorded as ::). */
typedef struct {
    char address[48]; /* zero-padded IPv6 text */
    char gateway[48]; /* zero-padded IPv6 text or empty */
    int link_local;   /* exactly 0/1, must match fe80::/10 */
} IPv6ConfigureMsg;

/* Real handler (dummy-handler tranche 13): MSG_NOTIFY
 * IPv6ConfigureMsg applies the producer configuration exactly
 * and all-or-nothing, and configures no interface. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int ipv6_handle_message(const Message* msg);

IPv6State* ipv6_module_state(void);
Module* ipv6_module(void);

#endif
