#ifndef IP_H
#define IP_H

#include "module.h"
#include "port.h"

#define IP_MAX_INTERFACES 4
#define IP_ADDR_LEN 16

typedef enum {
    IP_TYPE_UNKNOWN,
    IP_TYPE_IPV4,
    IP_TYPE_IPV6
} IPType;

typedef struct {
    char address[IP_ADDR_LEN];
    char netmask[IP_ADDR_LEN];
    int prefix_length;
    IPType type;
    int up;
} IPInterface;

typedef struct {
    int interface_count;
    IPInterface interfaces[IP_MAX_INTERFACES];
    char default_gateway[IP_ADDR_LEN];
} IPState;

void ip_init(void* state);
void ip_run(void* state);
void ip_cleanup(void* state);

int ip_add_interface(IPState* ip, const char* address, const char* netmask, IPType type);
int ip_set_gateway(IPState* ip, const char* gateway);
const char* ip_get_address(IPState* ip, int interface_index);

/* Binary MSG_NOTIFY payload for ip_handle_message. Address and
 * netmask are dotted-quad text (IP_ADDR_LEN holds IPv4 only);
 * an empty netmask is unreported, never defaulted. */
typedef struct {
    char address[IP_ADDR_LEN]; /* zero-padded dotted quad */
    char netmask[IP_ADDR_LEN]; /* zero-padded dotted quad or empty */
    int prefix_length;         /* -1 unreported, else 0..32 */
    int type;                  /* IPType: UNKNOWN or IPV4 */
    int up;                    /* producer-reported, exactly 0/1 */
} IPInterfaceMsg;

/* Real handler (dummy-handler tranche 13): MSG_NOTIFY
 * IPInterfaceMsg appends one producer-reported interface
 * exactly and configures nothing; duplicates and a full table
 * reject. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int ip_handle_message(const Message* msg);

IPState* ip_module_state(void);
Module* ip_module(void);

#endif
