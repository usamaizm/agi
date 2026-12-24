#ifndef INTERCONNECT_H
#define INTERCONNECT_H
/* Processor-independent AGI connectivity contracts. See docs/HARDWARE_FABRIC.md. */
#include "error.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>
#define INTERCONNECT_MAX_BACKENDS 8
#define INTERCONNECT_MAX_PROVIDERS 16
#define INTERCONNECT_PROVIDER_NAME_MAX 48
typedef enum { INTERCONNECT_LINK_UCIE=1, INTERCONNECT_LINK_PCIE=2, INTERCONNECT_LINK_ETHERNET=3 } InterconnectLink;
typedef enum { INTERCONNECT_PROTOCOL_PCIE=1, INTERCONNECT_PROTOCOL_CXL=2, INTERCONNECT_PROTOCOL_ETHERNET=3 } InterconnectProtocol;
typedef struct { InterconnectLink link; InterconnectProtocol protocol; } InterconnectPath;
typedef enum {
 INTERCONNECT_TRANSPORT_UCIE=1, INTERCONNECT_TRANSPORT_CXL, INTERCONNECT_TRANSPORT_PCIE,
 INTERCONNECT_TRANSPORT_ETHERNET, INTERCONNECT_TRANSPORT_SHARED_MEMORY,
 INTERCONNECT_TRANSPORT_SOCKET, INTERCONNECT_TRANSPORT_IN_PROCESS,
 INTERCONNECT_TRANSPORT_LEGACY_BUS, INTERCONNECT_TRANSPORT_LEGACY_STORAGE
} InterconnectTransport;
enum {
 INTERCONNECT_CAP_MESSAGES=UINT64_C(1)<<0, INTERCONNECT_CAP_BULK_TRANSFER=UINT64_C(1)<<1,
 INTERCONNECT_CAP_COHERENT_MEMORY=UINT64_C(1)<<2, INTERCONNECT_CAP_DMA=UINT64_C(1)<<3,
 INTERCONNECT_CAP_REMOTE=UINT64_C(1)<<4, INTERCONNECT_CAP_ORDERED=UINT64_C(1)<<5,
 INTERCONNECT_CAP_SOFTWARE=UINT64_C(1)<<6, INTERCONNECT_CAP_LEGACY=UINT64_C(1)<<7
};
typedef struct {
 uint64_t flags; uint32_t protocol_revision; uint32_t hardware_generation;
 uint64_t max_payload_bytes; uint64_t link_rate_mbps;
} InterconnectCapabilities;
typedef agi_status (*InterconnectSendFn)(void*,const char*,const char*,const void*,size_t,MessageType,uint64_t);
typedef struct { InterconnectPath path; InterconnectSendFn send; void *context; char name[INTERCONNECT_PROVIDER_NAME_MAX]; } InterconnectBackend;
typedef struct {
 InterconnectTransport transport; InterconnectCapabilities capabilities; int priority;
 InterconnectSendFn send; void *context; char name[INTERCONNECT_PROVIDER_NAME_MAX];
} InterconnectProvider;
typedef struct {
 uint64_t required_flags; uint64_t minimum_payload_bytes;
 uint32_t minimum_protocol_revision; int allow_legacy; int allow_software;
} InterconnectRequirements;
typedef struct {
 char provider_name[INTERCONNECT_PROVIDER_NAME_MAX];
 InterconnectTransport transport; InterconnectCapabilities capabilities;
} InterconnectSelection;
typedef struct {
 char provider_name[INTERCONNECT_PROVIDER_NAME_MAX];
 InterconnectTransport transport; int priority;
 InterconnectCapabilities capabilities;
 uint64_t attempts; uint64_t successes; uint64_t fallbacks;
} InterconnectProviderInfo;
/* Original path registry retained for source compatibility. */
agi_status interconnect_register_backend(InterconnectPath,const char*,InterconnectSendFn,void*);
agi_status interconnect_unregister_backend(InterconnectPath);
agi_status interconnect_send(InterconnectPath,const char*,const char*,const void*,size_t,uint64_t);
int interconnect_backend_registered(InterconnectPath);
/* Startup-time provider registration; larger priority wins. */
agi_status interconnect_register_provider(const char*,InterconnectTransport,int,InterconnectCapabilities,InterconnectSendFn,void*);
agi_status interconnect_unregister_provider(const char*);
agi_status interconnect_select_provider(const InterconnectRequirements*,InterconnectSelection*);
/* Tries lower-priority eligible providers only on NOT_FOUND or STATE.
 * IO/INVALID errors are returned; no match returns NOT_FOUND. */
agi_status interconnect_send_auto(const InterconnectRequirements*,const char*,const char*,const void*,size_t,MessageType,uint64_t,InterconnectSelection*);
/* Software implementations over the existing in-process message bus.
 * The UCIe-labelled provider is a logical fabric adapter, not a UCIe PHY. */
agi_status interconnect_register_ucie_software_provider(void);
agi_status interconnect_register_local_bus_provider(void);
size_t interconnect_provider_count(void);
agi_status interconnect_provider_info(size_t,InterconnectProviderInfo*);
agi_status interconnect_find_provider(const char*,InterconnectProviderInfo*);
const char *interconnect_transport_name(InterconnectTransport);
void interconnect_reset(void);
#endif
