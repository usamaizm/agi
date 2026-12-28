/*
 * Test fixture plugin for dynload: a real shared library, built
 * by the test_dynload Makefile rule, that joins the bus purely by
 * being loaded. It receives "ping" on its rx ID and answers
 * "pong" on its tx ID through the host API table — it links no
 * AGI code and knows no bus internals beyond dynload.h.
 */
#include "dynload.h"

#include <string.h>

#if defined(_WIN32)
#define FIXTURE_EXPORT __declspec(dllexport)
#else
#define FIXTURE_EXPORT __attribute__((visibility("default")))
#endif

#define FIXTURE_TX_ID 0x1D100u
#define FIXTURE_RX_ID 0x1D101u

static const DynLoadHostApi* g_host;
static int g_received;

static int fixture_handler(const NodeBusFrame* frame, void* state) {
    (void)state;
    if (frame->id != FIXTURE_RX_ID || g_host == NULL ||
        g_host->publish == NULL) {
        return -1;
    }
    g_received++;
    if (frame->size == 5 && memcmp(frame->data, "ping", 5) == 0) {
        return g_host->publish("dynload_fixture", FIXTURE_TX_ID,
                               "pong", 5);
    }
    return 0;
}

static int fixture_init(const DynLoadHostApi* host) {
    if (host == NULL || host->struct_size < sizeof(DynLoadHostApi) ||
        host->abi_major != DYNLOAD_ABI_MAJOR || host->publish == NULL) {
        return -1;
    }
    g_host = host;
    g_received = 0;
    return 0;
}

static void fixture_shutdown(void) {
    g_host = NULL;
}

static const uint32_t fixture_tx[] = {FIXTURE_TX_ID};
static const uint32_t fixture_rx[] = {FIXTURE_RX_ID};

static const NodeBusDescriptor fixture_descriptor = {
    "dynload_fixture",
    NODE_BUS_PROTOCOL_MAJOR,
    NODE_BUS_PROTOCOL_MINOR,
    fixture_tx, 1,
    fixture_rx, 1,
    0,
    NODE_BUS_TRANSPORT_IN_PROCESS,
    fixture_handler,
    NULL,
    NULL
};

static const DynLoadPlugin fixture_plugin = {
    (uint32_t)sizeof(DynLoadPlugin),
    DYNLOAD_ABI_MAJOR,
    DYNLOAD_ABI_MINOR,
    &fixture_descriptor,
    fixture_init,
    fixture_shutdown
};

FIXTURE_EXPORT const DynLoadPlugin* agi_dynload_plugin_entry(void) {
    return &fixture_plugin;
}
