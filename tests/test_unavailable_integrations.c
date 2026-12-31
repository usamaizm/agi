#include "network.h"
#include "http.h"
#include "https.h"
#include "internet.h"
#include "socket.h"
#include "tcp.h"
#include "networks.h"
#include "i2p.h"
#include "p2p.h"
#include "server.h"
#include "ipv4.h"
#include "ipv6.h"
#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "motor.h"
#include "sockets.h"
#include "ip.h"
#include "placeholder_capability.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* The test exercises APIs only; module factory functions are not under test. */
void module_create(Module* m, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)m; (void)name; (void)state; (void)init; (void)run; (void)cleanup;
}

int main(void) {
    NetworkState network;
    network_init(&network);
    assert(network_fetch(&network, "https://example.invalid") == NETWORK_ERR_UNSUPPORTED);
    assert(!network_is_connected(&network));
    assert(network.status_code == 0);
    assert(network_get_response(&network) == NULL);

    HTTPState http;
    http_init(&http);
    assert(http_get(&http, "https://example.invalid") == HTTP_ERR_UNSUPPORTED);
    assert(http_post(&http, "https://example.invalid", "body") == HTTP_ERR_UNSUPPORTED);

    HTTPSState https;
    https_init(&https);
    assert(https_get(&https, "https://example.invalid") == HTTP_ERR_UNSUPPORTED);

    InternetState internet;
    internet_init(&internet);
    assert(internet_request(&internet, "https://example.invalid", HTTP_METHOD_GET, "") == INTERNET_ERR_UNSUPPORTED);
    assert(internet_download(&internet, "https://example.invalid", "file") == INTERNET_ERR_UNSUPPORTED);
    assert(!internet.connected);
    assert(internet_get_response(&internet, 0) == NULL);

    SocketState sockets;
    socket_init(&sockets);
    assert(socket_create(&sockets, SOCKET_DOMAIN_INET, SOCKET_TYPE_STREAM) == SOCKET_ERR_UNSUPPORTED);
    assert(socket_bind(&sockets, 1, "127.0.0.1", 8080) == SOCKET_ERR_UNSUPPORTED);
    assert(socket_listen(&sockets, 1, 4) == SOCKET_ERR_UNSUPPORTED);
    assert(socket_connect(&sockets, 1, "127.0.0.1", 8080) == SOCKET_ERR_UNSUPPORTED);
    assert(socket_accept(&sockets, 1) == SOCKET_ERR_UNSUPPORTED);

    TCPModuleState tcp;
    tcp_init(&tcp);
    assert(tcp_listen(&tcp, 8080) == TCP_ERR_UNSUPPORTED);
    assert(tcp_connect(&tcp, "127.0.0.1", 8080) == TCP_ERR_UNSUPPORTED);
    assert(tcp_accept(&tcp) == TCP_ERR_UNSUPPORTED);
    assert(tcp_send(&tcp, 0, "x", 1) == TCP_ERR_UNSUPPORTED);
    assert(tcp_close(&tcp, 0) == TCP_ERR_UNSUPPORTED);

    NetworksState networks;
    networks_init(&networks);
    assert(networks_add(&networks, "local-profile", 0) == 0);
    assert(networks_connect(&networks, "local-profile") == NETWORKS_ERR_UNSUPPORTED);
    assert(networks_disconnect(&networks, "local-profile") == NETWORKS_ERR_UNSUPPORTED);
    assert(networks_send(&networks, "local-profile", "x", 1) == NETWORKS_ERR_UNSUPPORTED);
    assert(networks_scan_all(&networks) == NETWORKS_ERR_UNSUPPORTED);

    I2PState i2p;
    i2p_init(&i2p);
    assert(i2p_create_tunnel(&i2p, "destination") == I2P_ERR_UNSUPPORTED);
    assert(i2p_add_peer(&i2p, "peer", "destination") == I2P_ERR_UNSUPPORTED);

    P2PState p2p;
    p2p_init(&p2p);
    assert(p2p_connect(&p2p, "peer", "127.0.0.1", 9000) == P2P_ERR_UNSUPPORTED);
    assert(p2p_disconnect(&p2p, "peer") == P2P_ERR_UNSUPPORTED);
    assert(p2p_send(&p2p, "peer", "x", 1) == P2P_ERR_UNSUPPORTED);

    ServerModuleState server;
    server_init(&server);
    assert(server_start(&server, "test", 8080) == SERVER_ERR_UNSUPPORTED);
    assert(server_stop(&server, "test") == SERVER_ERR_UNSUPPORTED);
    assert(server_restart(&server, "test") == SERVER_ERR_UNSUPPORTED);
    assert(server_get_status(&server, "test") == SERVER_ERR_UNSUPPORTED);

    IPv4State ipv4;
    ipv4_init(&ipv4);
    assert(ipv4_dhcp_request(&ipv4) == IPV4_ERR_UNSUPPORTED);

    IPv6State ipv6;
    ipv6_init(&ipv6);
    assert(ipv6_generate_link_local(&ipv6, "00:00:00:00:00:00") == IPV6_ERR_UNSUPPORTED);


    VisionState vision;
    vision_init(&vision);
    assert(vision_get_brightness(&vision) == VISION_ERR_UNSUPPORTED);
    assert(vision_detect_motion(&vision) == VISION_ERR_UNSUPPORTED);

    HearingState hearing;
    hearing_init(&hearing);
    assert(hearing_get_volume(&hearing) < 0.0f);
    assert(hearing_detect_speech(&hearing) == HEARING_ERR_UNSUPPORTED);

    SpeechState speech;
    speech_init(&speech);
    speech_say(&speech, "text-only output");
    assert(strcmp(speech.output, "text-only output") == 0);

    MotorState motor;
    motor_init(&motor);
    motor_run(&motor);
    assert(motor.plan_count == 0);

    /* Placeholder capability reporting: all 18 placeholder modules
     * report unavailable with a reason, and the probe agrees with
     * the operation APIs probed above. */
    assert(placeholder_capability_count() == 18);
    const char* expected[] = {
        "hearing", "http", "https", "i2p", "internet", "ip", "ipv4",
        "ipv6", "motor", "network", "networks", "p2p", "server",
        "socket", "sockets", "speech", "tcp", "vision"
    };
    for (size_t i = 0; i < placeholder_capability_count(); ++i) {
        const PlaceholderCapability* entry = placeholder_capability_at(i);
        assert(entry != NULL);
        assert(strcmp(entry->module, expected[i]) == 0);
        assert(entry->capability[0] != '\0');
        assert(entry->reason[0] != '\0');
        assert(entry->local_scope[0] != '\0');
        assert(entry->unsupported_status == -2 ||
               entry->unsupported_status == 0);
        assert(placeholder_capability_find(entry->module) == entry);
        assert(placeholder_capability_unavailable(entry->module) == 1);
        if (i > 0) {
            const PlaceholderCapability* prev =
                placeholder_capability_at(i - 1);
            assert(strcmp(prev->module, entry->module) < 0);
        }
    }
    assert(placeholder_capability_at(18) == NULL);
    assert(placeholder_capability_find(NULL) == NULL);
    assert(placeholder_capability_find("") == NULL);
    assert(placeholder_capability_find("cognition") == NULL);
    assert(placeholder_capability_unavailable("cognition") == 0);
    assert(placeholder_capability_unavailable(NULL) == 0);

    /* Probe/handler agreement for the modules whose operation
     * status is recorded as -2 but not probed above, and honest
     * bookkeeping-only behaviour for the status-0 modules. */
    SocketsState managed;
    sockets_init(&managed);
    assert(sockets_create(&managed, SOCKET_DOMAIN_INET,
                          SOCKET_TYPE_STREAM) ==
           placeholder_capability_find("sockets")->unsupported_status);
    assert(sockets_shutdown(&managed, 1, 0) == SOCKET_ERR_UNSUPPORTED);
    assert(placeholder_capability_find("http")->unsupported_status ==
           HTTP_ERR_UNSUPPORTED);
    assert(placeholder_capability_find("vision")->unsupported_status ==
           VISION_ERR_UNSUPPORTED);
    assert(placeholder_capability_find("hearing")->unsupported_status ==
           HEARING_ERR_UNSUPPORTED);
    assert(placeholder_capability_find("ip")->unsupported_status == 0);
    assert(placeholder_capability_find("motor")->unsupported_status == 0);
    assert(placeholder_capability_find("speech")->unsupported_status == 0);
    assert(speech_is_speaking(&speech) == 0);

    puts("unsupported integrations fail explicitly; no simulated success");
    return 0;
}
