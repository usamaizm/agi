#include "module_server.h"
#include "ethernet_udp.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Stub for the full registry: this test pins module_server's own
 * idempotence/status contract, not the 269-module registration. */
static int registry_calls;
static int registry_failures = 3;
int module_registry_register_all(void) {
    registry_calls++;
    return registry_failures;
}

static void test_module_server(void) {
    ModuleServerStatus status;

    module_server_status(NULL); /* ignored, no crash */
    module_server_status(&status);
    assert(status.declared_modules == MOD_COUNT);
    assert(status.declared_modules > 0);
    assert(status.registration_attempted == 0);
    assert(status.registration_failures == 0);
    assert(status.registered_modules == kernel_module_count());

    assert(module_server_register_all() == registry_failures);
    assert(registry_calls == 1);
    module_server_status(&status);
    assert(status.registration_attempted == 1);
    assert(status.registration_failures == registry_failures);

    /* Idempotent: no second registration pass, same recorded result. */
    assert(module_server_register_all() == registry_failures);
    register_all_modules();
    assert(registry_calls == 1);
}

static void test_ethernet_udp_unavailable_auth(void) {
    AgiUdpTransport transport;
    AgiUdpTransportStatus status;
    const char payload[] = "never sent";

    agi_udp_transport_status(NULL, NULL);
    agi_udp_transport_status(NULL, &status);
    assert(status.started == 0 && status.authenticated == 0);
    assert(agi_udp_transport_require_authenticated(NULL) == AGI_ERR_INVALID);

    assert(agi_udp_transport_init(&transport) == AGI_OK);
    agi_udp_transport_status(&transport, &status);
    assert(status.started == 0);
    assert(status.authenticated == 0);
    assert(status.provider_eligible == 0);
    assert(status.kernel_ingress_eligible == 0);
    assert(status.bound_port == 0);
    assert(status.peer_count == 0);

    /* The production auth gate and both legacy promotion paths fail
     * closed. No socket is started anywhere in this test. */
    assert(agi_udp_transport_require_authenticated(&transport) == AGI_ERR_STATE);
    assert(agi_udp_transport_register_provider(&transport, "agi-ethernet-udp", 50)
           == AGI_ERR_STATE);
    assert(agi_udp_transport_poll_kernel(&transport, 0) == AGI_ERR_STATE);
    assert(agi_udp_transport_send(&transport, "node-a.memory",
                                  "node-b.reasoning", payload,
                                  sizeof(payload), MSG_REQUEST, 1)
           == AGI_ERR_INVALID);

    /* Recording a peer is bookkeeping only; it does not authenticate
     * the transport or make it eligible. */
    assert(agi_udp_transport_add_peer(&transport, "node-b.reasoning",
                                      "127.0.0.1", 9) == AGI_OK);
    agi_udp_transport_status(&transport, &status);
    assert(status.peer_count == 1);
    assert(status.started == 0 && status.authenticated == 0);
    assert(agi_udp_transport_require_authenticated(&transport) == AGI_ERR_STATE);

    agi_udp_transport_stop(&transport);
    agi_udp_transport_status(&transport, &status);
    assert(status.started == 0 && status.bound_port == 0);
}

int main(void) {
    test_module_server();
    test_ethernet_udp_unavailable_auth();
    puts("test_server_transport_callers: OK");
    return 0;
}
