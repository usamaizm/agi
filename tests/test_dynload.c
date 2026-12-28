#include "dynload.h"
#include "kernel.h"
#include "node_bus.h"
#include "reactor.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/*
 * Dynamic loading: an unknown module whose code was never linked
 * into this binary joins the bus by being loaded from a shared
 * library, exchanges frames through the host API, unloads cleanly
 * (node gone, library closed), and can load again. Every failure
 * path — bare filename, missing file, library without the entry
 * point, duplicate load — fails closed with nothing registered.
 */

#define FIXTURE_TX_ID 0x1D100u
#define FIXTURE_RX_ID 0x1D101u

typedef struct {
    char payloads[8][16];
    int count;
} Recorder;

static int record_handler(const NodeBusFrame* frame, void* state) {
    Recorder* rec = (Recorder*)state;
    size_t copy;
    assert(rec->count < 8);
    copy = frame->size < sizeof(rec->payloads[0]) - 1
               ? frame->size
               : sizeof(rec->payloads[0]) - 1;
    memcpy(rec->payloads[rec->count], frame->data, copy);
    rec->payloads[rec->count][copy] = '\0';
    rec->count++;
    return 0;
}

int main(int argc, char** argv) {
    const char* fixture = argc > 1 ? argv[1]
                                   : "tests/test_dynload_plugin.so";
    DynLoadPluginInfo info;
    NodeBusNodeInfo node_info;
    Recorder rec = {0};
    static const uint32_t tester_tx[] = {FIXTURE_RX_ID};
    static const uint32_t tester_rx[] = {FIXTURE_TX_ID};
    NodeBusDescriptor tester = {0};

    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    node_bus_init();
    assert(dynload_init() == DYNLOAD_OK);
    assert(dynload_supported() == 1);
    assert(dynload_count() == 0);

    /* Fail-closed admission: no search path, no guessing. */
    assert(dynload_load(NULL, NULL) == DYNLOAD_ERR_INVALID);
    assert(dynload_load("", NULL) == DYNLOAD_ERR_INVALID);
    assert(dynload_load("bare_plugin.so", NULL) == DYNLOAD_ERR_INVALID);
    assert(dynload_load("tests/no_such_plugin.so", NULL) ==
           DYNLOAD_ERR_OPEN);
    /* A real file that is not a plugin: this test binary itself. */
    assert(dynload_load("./tests/test_dynload", NULL) != DYNLOAD_OK);
    assert(dynload_count() == 0);
    assert(node_bus_count() == 0);
    assert(dynload_stats()->load_failures == 5);

    /* Load the fixture: code that was never linked in joins. */
    assert(dynload_load(fixture, &info) == DYNLOAD_OK);
    assert(strcmp(info.name, "dynload_fixture") == 0);
    assert(info.registered == 1);
    assert(info.abi_major == DYNLOAD_ABI_MAJOR);
    assert(dynload_count() == 1);
    assert(node_bus_find("dynload_fixture", &node_info) == NODE_BUS_OK);
    assert(node_info.tx_count == 1 && node_info.tx_ids[0] == FIXTURE_TX_ID);
    assert(node_bus_producer_of(FIXTURE_TX_ID, &node_info) == NODE_BUS_OK);
    assert(strcmp(node_info.name, "dynload_fixture") == 0);

    /* Duplicate load of the same path rejects; still one node. */
    assert(dynload_load(fixture, NULL) == DYNLOAD_ERR_DUPLICATE);
    assert(dynload_count() == 1);
    assert(node_bus_count() == 1);

    /* Reset while loaded refuses rather than orphaning the node. */
    assert(dynload_init() == DYNLOAD_ERR_INVALID);
    assert(dynload_count() == 1);

    /* A linked-in tester node talks to the loaded plugin. */
    tester.name = "dynload_tester";
    tester.version_major = NODE_BUS_PROTOCOL_MAJOR;
    tester.version_minor = NODE_BUS_PROTOCOL_MINOR;
    tester.tx_ids = tester_tx;
    tester.tx_count = 1;
    tester.rx_ids = tester_rx;
    tester.rx_count = 1;
    tester.transport = NODE_BUS_TRANSPORT_IN_PROCESS;
    tester.handler = record_handler;
    tester.state = &rec;
    assert(node_bus_register(&tester) == NODE_BUS_OK);

    assert(node_bus_publish("dynload_tester", FIXTURE_RX_ID,
                            "ping", 5) == NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0); /* plugin handler runs, replies */
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(rec.count == 1);
    assert(strcmp(rec.payloads[0], "pong") == 0);

    /* Unload: node leaves the bus, library closes. */
    assert(dynload_unload("no_such_plugin") == DYNLOAD_ERR_NOT_FOUND);
    assert(dynload_unload("dynload_fixture") == DYNLOAD_OK);
    assert(dynload_count() == 0);
    assert(node_bus_find("dynload_fixture", &node_info) ==
           NODE_BUS_ERR_NOT_FOUND);
    assert(node_bus_publish("dynload_tester", FIXTURE_RX_ID,
                            "ping", 5) == NODE_BUS_ERR_NO_RECEIVER);

    /* Reload the same library: proves the close was real. */
    assert(dynload_load(fixture, &info) == DYNLOAD_OK);
    assert(dynload_discover(0, &info) == DYNLOAD_OK);
    assert(strcmp(info.name, "dynload_fixture") == 0);
    assert(dynload_discover(1, &info) == DYNLOAD_ERR_NOT_FOUND);
    assert(node_bus_publish("dynload_tester", FIXTURE_RX_ID,
                            "ping", 5) == NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(rec.count == 2);
    assert(strcmp(rec.payloads[1], "pong") == 0);
    assert(dynload_unload("dynload_fixture") == DYNLOAD_OK);

    assert(dynload_stats()->loads == 2);
    assert(dynload_stats()->unloads == 2);
    assert(node_bus_unregister("dynload_tester") == NODE_BUS_OK);

    printf("test_dynload: OK\n");
    return 0;
}
