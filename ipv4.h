#ifndef IPV4_H
#define IPV4_H

#include "module.h"
#include "port.h"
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

/* Binary MSG_NOTIFY payload for ipv4_handle_message. Empty
 * netmask/gateway are unreported (recorded as 0.0.0.0). */
typedef struct {
    char address[16]; /* zero-padded dotted quad */
    char netmask[16]; /* zero-padded dotted quad or empty */
    char gateway[16]; /* zero-padded dotted quad or empty */
    int dhcp_enabled; /* producer declaration, exactly 0/1 */
} IPv4ConfigureMsg;

/* Real handler (dummy-handler tranche 13): MSG_NOTIFY
 * IPv4ConfigureMsg applies the producer configuration exactly
 * and all-or-nothing, and performs no DHCP. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int ipv4_handle_message(const Message* msg);

IPv4State* ipv4_module_state(void);
Module* ipv4_module(void);

#endif
