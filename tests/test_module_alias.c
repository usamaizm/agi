#include "kernel.h"
#include "module_alias.h"
#include "node_bus.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int received;
static uint32_t received_id;

static int alias_handler(const NodeBusFrame* frame, void* state) {
    (void)state;
    received++;
    received_id = frame->id;
    return 0;
}

static int sink_handler(const NodeBusFrame* frame, void* state) {
    (void)frame;
    (void)state;
    return 0;
}

int main(void) {
    /* Table invariants and resolution. */
    assert(module_alias_table_valid() == 1);
    assert(module_alias_count() == 17);
    assert(strcmp(module_alias_resolve("containers"), "container") == 0);
    assert(strcmp(module_alias_resolve("compiler"), "compile") == 0);
    assert(strcmp(module_alias_resolve("compiling"), "compile") == 0);
    assert(strcmp(module_alias_resolve("jump"), "branch") == 0);
    assert(module_alias_resolve("container") == NULL);
    assert(module_alias_resolve("no_such_module") == NULL);
    assert(module_alias_resolve(NULL) == NULL);
    assert(strcmp(module_alias_canonicalize("tokens"), "token") == 0);
    assert(strcmp(module_alias_canonicalize("token"), "token") == 0);
    assert(module_alias_canonicalize("cognition") == NULL);
    assert(module_alias_is_alias("values") == 1);
    assert(module_alias_is_canonical("value") == 1);
    assert(module_alias_is_canonical("values") == 0);

    /* error/errors both stay: neither aliases the other. */
    assert(module_alias_resolve("error") == NULL);
    assert(module_alias_resolve("errors") == NULL);
    assert(module_alias_canonicalize("error") == NULL);
    assert(module_alias_canonicalize("errors") == NULL);

    /* Every alias resolves to a canonical that is not itself an
     * alias (no chains), with a unique in-partition report ID. */
    for (size_t i = 0; i < module_alias_count(); i++) {
        const ModuleAlias* a = module_alias_at(i);
        assert(a != NULL);
        assert(module_alias_is_alias(a->canonical) == 0);
        assert(a->report_id >= MODULE_ALIAS_ID_BASE);
        assert(a->report_id <= NODE_BUS_ID_MAX);
        for (size_t j = i + 1; j < module_alias_count(); j++)
            assert(a->report_id != module_alias_at(j)->report_id);
    }
    assert(module_alias_at(module_alias_count()) == NULL);

    /* Descriptor: receive-only, fail-closed on bad input. */
    NodeBusDescriptor desc;
    uint32_t rx_storage = 0;
    memset(&desc, 0xAA, sizeof(desc));
    assert(module_alias_descriptor("nope", alias_handler, NULL,
                                   &rx_storage, &desc) == -1);
    assert(module_alias_descriptor("containers", NULL, NULL,
                                   &rx_storage, &desc) == -1);
    assert(module_alias_descriptor("containers", alias_handler, NULL,
                                   NULL, &desc) == -1);
    assert(module_alias_descriptor("containers", alias_handler, NULL,
                                   &rx_storage, &desc) == 0);
    assert(strcmp(desc.name, "containers") == 0);
    assert(desc.tx_count == 0 && desc.tx_ids == NULL);
    assert(desc.rx_count == 1 && desc.rx_ids[0] == rx_storage);
    assert(desc.capabilities == NODE_BUS_CAP_CONSUME);

    /* The alias descriptor joins the bus and receives frames
     * addressed to its report ID. (In production the alias name
     * is still a stock module, so registration there rejects as
     * duplicate until a later slice retires the stock entry;
     * this isolated kernel has no stock ports.) */
    kernel_init();
    node_bus_init();
    assert(node_bus_register(&desc) == NODE_BUS_OK);
    uint32_t producer_tx[] = {rx_storage};
    NodeBusDescriptor producer = {
        .name = "alias_probe",
        .version_major = NODE_BUS_PROTOCOL_MAJOR,
        .version_minor = 0,
        .tx_ids = producer_tx,
        .tx_count = 1,
        .rx_ids = NULL,
        .rx_count = 0,
        .capabilities = NODE_BUS_CAP_PRODUCE,
        .transport = NODE_BUS_TRANSPORT_IN_PROCESS,
        .handler = sink_handler,
        .state = NULL,
        .run = NULL,
    };
    assert(node_bus_register(&producer) == NODE_BUS_OK);
    assert(node_bus_publish("alias_probe", rx_storage, "hi", 2) ==
           NODE_BUS_OK);
    assert(node_bus_dispatch_all(4) == 1);
    kernel_poll_once(0);
    assert(received == 1);
    assert(received_id == rx_storage);

    printf("test_module_alias: OK\n");
    return 0;
}
