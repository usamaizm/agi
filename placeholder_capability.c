#include "placeholder_capability.h"

#include <string.h>

/*
 * One entry per placeholder module, sorted by module name. The
 * unsupported_status values mirror the per-module
 * *_ERR_UNSUPPORTED macros (-2) where an operation API exists;
 * modules with bookkeeping only (ip, motor, speech) record 0 —
 * there is no operation to refuse, and none may be simulated.
 * tests/test_unavailable_integrations.c probes representative
 * operations against this table so probe and handler agree.
 */
static const PlaceholderCapability placeholder_capabilities[] = {
    { "hearing", "microphone audio capture and speech detection",
      "no microphone or audio source is configured",
      "records producer-supplied sound labels only", -2 },
    { "http", "HTTP client transport",
      "no HTTP transport is implemented",
      "records intended requests only; sends nothing", -2 },
    { "https", "HTTPS client transport with certificate verification",
      "no TLS transport is implemented",
      "records producer-reported certificates only; verifies nothing", -2 },
    { "i2p", "I2P tunnels and peer transport",
      "no I2P transport or daemon adapter exists",
      "records producer-reported tunnel/peer descriptors only", -2 },
    { "internet", "Internet request transport",
      "no Internet transport is implemented",
      "records intended requests only; sends nothing", -2 },
    { "ip", "IP interface configuration",
      "no interface configuration adapter exists",
      "records producer-reported interface descriptors only", 0 },
    { "ipv4", "IPv4 configuration and DHCP",
      "no DHCP client or interface adapter is implemented",
      "parses/formats addresses and records producer configuration only", -2 },
    { "ipv6", "IPv6 configuration and link-local generation",
      "no interface address configuration adapter exists",
      "parses/formats addresses and records producer configuration only", -2 },
    { "motor", "physical actuation",
      "no actuator backend is connected",
      "advances in-memory action plans only", 0 },
    { "network", "network fetch transport",
      "no network transport is implemented",
      "records producer-declared endpoints only; fetches nothing", -2 },
    { "networks", "network discovery and transport",
      "no network discovery or transport is implemented",
      "records local network profiles only; connects to nothing", -2 },
    { "p2p", "peer-to-peer transport",
      "no peer transport is implemented",
      "records producer-reported peers only; contacts nobody", -2 },
    { "server", "listening network server",
      "no listening server is implemented",
      "records producer-reported server descriptors only; starts nothing", -2 },
    { "socket", "OS socket operations",
      "no OS socket adapter is implemented",
      "records producer-reported socket descriptors only; creates nothing", -2 },
    { "sockets", "managed OS socket operations",
      "no OS socket adapter is implemented",
      "records producer-reported managed descriptors only; creates nothing", -2 },
    { "speech", "speech synthesis and audio output",
      "no synthesiser or audio output device is connected",
      "stores pending speech text only; speaking stays off", 0 },
    { "tcp", "TCP transport",
      "no TCP transport is implemented",
      "records producer-reported connections only; opens nothing", -2 },
    { "vision", "camera capture and visual detection",
      "no camera or frame source is configured",
      "records producer-supplied object labels only", -2 },
};

size_t placeholder_capability_count(void) {
    return sizeof(placeholder_capabilities) /
           sizeof(placeholder_capabilities[0]);
}

const PlaceholderCapability* placeholder_capability_at(size_t index) {
    if (index >= placeholder_capability_count()) return NULL;
    return &placeholder_capabilities[index];
}

const PlaceholderCapability* placeholder_capability_find(const char* module) {
    if (!module || module[0] == '\0') return NULL;
    for (size_t i = 0; i < placeholder_capability_count(); ++i) {
        if (strcmp(placeholder_capabilities[i].module, module) == 0)
            return &placeholder_capabilities[i];
    }
    return NULL;
}

int placeholder_capability_unavailable(const char* module) {
    return placeholder_capability_find(module) != NULL;
}
