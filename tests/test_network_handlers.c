/* Dummy-handler tranche 13: network-cluster handler contracts.
 * Accept records exactly; unknown types and malformed payloads
 * reject (-1) with state untouched; nothing fabricates a
 * connection, traffic, response, or address. */
#include "network.h"
#include "networks.h"
#include "internet.h"
#include "ip.h"
#include "ipv4.h"
#include "ipv6.h"
#include "port.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void test_network(void) {
    network_init(network_module_state());
    NetworkState* net = network_module_state();
    NetworkUrlMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.url, "https://example.invalid/path");
    Message msg = notify(&good, sizeof(good));
    assert(network_handle_message(&msg) == 0);
    assert(strcmp(net->url, good.url) == 0);
    assert(net->connected == 0 && net->status_code == 0);
    assert(net->response[0] == '\0' && net->header_count == 0);

    NetworkUrlMsg bad;
    memset(&bad, 0, sizeof(bad));
    msg = notify(&bad, sizeof(bad));
    assert(network_handle_message(&msg) == -1);
    strcpy(bad.url, "has space");
    msg = notify(&bad, sizeof(bad));
    assert(network_handle_message(&msg) == -1);
    memset(&bad, 'a', sizeof(bad)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(network_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    strcpy(bad.url, "https://x.invalid");
    bad.url[40] = 'z'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(network_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(network_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(network_handle_message(&msg) == -1);
    assert(network_handle_message(NULL) == -1);
    assert(strcmp(net->url, good.url) == 0);

    /* Unsupported fetch is not a state change. */
    assert(network_fetch(net, "https://other.invalid") ==
           NETWORK_ERR_UNSUPPORTED);
    assert(strcmp(net->url, good.url) == 0);
    assert(network_fetch(net, "") == -1);
    assert(!network_is_connected(net));
    assert(network_get_response(net) == NULL);
    for (int i = 0; i < 200; i++) network_run(net);
    assert(strcmp(net->url, good.url) == 0 && net->connected == 0);
}

static void test_networks(void) {
    networks_init(networks_module_state());
    NetworksState* ns = networks_module_state();
    NetworksProfileMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "local-profile");
    good.type = 2;
    Message msg = notify(&good, sizeof(good));
    assert(networks_handle_message(&msg) == 0);
    assert(ns->entry_count == 1 && ns->active_count == 0);
    assert(strcmp(ns->network_entries[0].name, "local-profile") == 0);
    assert(ns->network_entries[0].type == 2);
    assert(ns->network_entries[0].connected == 0);
    assert(ns->network_entries[0].bytes_transferred == 0);
    assert(networks_get_status(ns, "local-profile") == 0);

    assert(networks_handle_message(&msg) == -1); /* duplicate */
    NetworksProfileMsg bad = good;
    strcpy(bad.name, "other");
    bad.type = -1;
    msg = notify(&bad, sizeof(bad));
    assert(networks_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    msg = notify(&bad, sizeof(bad));
    assert(networks_handle_message(&msg) == -1);
    memset(bad.name, 'a', sizeof(bad.name));
    bad.type = 0;
    msg = notify(&bad, sizeof(bad));
    assert(networks_handle_message(&msg) == -1);
    assert(ns->entry_count == 1);

    assert(networks_add(ns, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", 0) == -1);
    assert(networks_connect(ns, "local-profile") ==
           NETWORKS_ERR_UNSUPPORTED);
    assert(ns->network_entries[0].connected == 0);
    assert(networks_send(ns, "local-profile", "x", 1) ==
           NETWORKS_ERR_UNSUPPORTED);
    assert(ns->network_entries[0].bytes_transferred == 0);
    assert(networks_scan_all(ns) == NETWORKS_ERR_UNSUPPORTED);
    assert(ns->last_scan == 0);

    char name[32];
    for (int i = 1; i < MAX_NETWORK_ENTRIES; i++) {
        snprintf(name, sizeof(name), "net-%d", i);
        assert(networks_add(ns, name, 0) == 0);
    }
    assert(networks_add(ns, "one-too-many", 0) == -1);
    assert(networks_remove(ns, "net-1") == 0);
    assert(ns->entry_count == MAX_NETWORK_ENTRIES - 1);
    for (int i = 0; i < 200; i++) networks_run(ns);
    assert(ns->active_count == 0 && ns->last_scan == 0);
}

static void test_internet(void) {
    internet_init(internet_module_state());
    InternetState* in = internet_module_state();
    InternetRequestMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.url, "https://example.invalid/");
    good.method = HTTP_METHOD_POST;
    Message msg = notify(&good, sizeof(good));
    assert(internet_handle_message(&msg) == 0);
    assert(in->request_count == 1);
    assert(strcmp(in->requests[0].url, good.url) == 0);
    assert(in->requests[0].method == HTTP_METHOD_POST);
    assert(in->requests[0].status_code == 0);
    assert(in->requests[0].response[0] == '\0');
    assert(in->requests[0].timestamp == 0);
    assert(strcmp(in->last_url, good.url) == 0);
    assert(in->connected == 0 && in->bytes_sent == 0 &&
           in->bytes_received == 0);

    InternetRequestMsg bad = good;
    bad.method = 99;
    msg = notify(&bad, sizeof(bad));
    assert(internet_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    msg = notify(&bad, sizeof(bad));
    assert(internet_handle_message(&msg) == -1);
    assert(in->request_count == 1);

    assert(internet_request(in, "https://example.invalid",
                            HTTP_METHOD_GET, "") ==
           INTERNET_ERR_UNSUPPORTED);
    assert(in->request_count == 1 && in->connected == 0);
    assert(internet_download(in, "https://example.invalid", "f") ==
           INTERNET_ERR_UNSUPPORTED);
    assert(internet_get_response(in, 0) == NULL);

    for (int i = 1; i < MAX_REQUESTS; i++) {
        msg = notify(&good, sizeof(good));
        assert(internet_handle_message(&msg) == 0);
    }
    msg = notify(&good, sizeof(good));
    assert(internet_handle_message(&msg) == -1); /* full */
    for (int i = 0; i < 200; i++) internet_run(in);
    assert(in->connected == 0 && in->bytes_sent == 0);
}

static void test_ip(void) {
    ip_init(ip_module_state());
    IPState* ip = ip_module_state();
    IPInterfaceMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.address, "192.168.1.10");
    strcpy(good.netmask, "255.255.255.0");
    good.prefix_length = 24;
    good.type = IP_TYPE_IPV4;
    good.up = 1;
    Message msg = notify(&good, sizeof(good));
    assert(ip_handle_message(&msg) == 0);
    assert(ip->interface_count == 1);
    assert(strcmp(ip->interfaces[0].address, "192.168.1.10") == 0);
    assert(ip->interfaces[0].prefix_length == 24);
    assert(ip->interfaces[0].up == 1);
    assert(strcmp(ip_get_address(ip, 0), "192.168.1.10") == 0);

    assert(ip_handle_message(&msg) == -1); /* duplicate */
    IPInterfaceMsg bad = good;
    strcpy(bad.address, "999.168.1.10");
    msg = notify(&bad, sizeof(bad));
    assert(ip_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.address, "10.0.0.2");
    bad.prefix_length = 16; /* inconsistent with /24 netmask */
    msg = notify(&bad, sizeof(bad));
    assert(ip_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.address, "10.0.0.2");
    strcpy(bad.netmask, "255.0.255.0"); /* non-contiguous */
    bad.prefix_length = -1;
    msg = notify(&bad, sizeof(bad));
    assert(ip_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.address, "10.0.0.2");
    bad.up = 2;
    msg = notify(&bad, sizeof(bad));
    assert(ip_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.address, "10.0.0.2");
    bad.type = IP_TYPE_IPV6; /* cannot fit IP_ADDR_LEN text */
    msg = notify(&bad, sizeof(bad));
    assert(ip_handle_message(&msg) == -1);
    assert(ip->interface_count == 1);

    /* Explicit add invents no default netmask and no up claim. */
    assert(ip_add_interface(ip, "10.0.0.3", NULL, IP_TYPE_IPV4) == 1);
    assert(ip->interfaces[1].netmask[0] == '\0');
    assert(ip->interfaces[1].prefix_length == -1);
    assert(ip->interfaces[1].up == 0);
    assert(ip_add_interface(ip, "10.0.0.300", NULL, IP_TYPE_IPV4) == -1);
    assert(ip_set_gateway(ip, "192.168.1.1") == 0);
    assert(ip_set_gateway(ip, "not-an-ip") == -1);
    assert(strcmp(ip->default_gateway, "192.168.1.1") == 0);
    for (int i = 0; i < 200; i++) ip_run(ip);
    assert(ip->interface_count == 2);
}

static void test_ipv4(void) {
    ipv4_init(ipv4_module_state());
    IPv4State* s = ipv4_module_state();
    IPv4ConfigureMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.address, "172.16.0.5");
    strcpy(good.netmask, "255.255.0.0");
    strcpy(good.gateway, "172.16.0.1");
    good.dhcp_enabled = 1;
    Message msg = notify(&good, sizeof(good));
    assert(ipv4_handle_message(&msg) == 0);
    assert(s->address.octet[0] == 172 && s->address.octet[3] == 5);
    assert(s->netmask.octet[1] == 255 && s->gateway.octet[3] == 1);
    assert(s->dhcp_enabled == 1);

    /* Invalid gateway: all-or-nothing, prior config stands. */
    IPv4ConfigureMsg bad = good;
    strcpy(bad.address, "10.1.1.1");
    strcpy(bad.gateway, "10.1.1.999");
    msg = notify(&bad, sizeof(bad));
    assert(ipv4_handle_message(&msg) == -1);
    assert(s->address.octet[0] == 172);
    bad = good;
    bad.dhcp_enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(ipv4_handle_message(&msg) == -1);
    assert(s->dhcp_enabled == 1);

    IPv4Address parsed;
    assert(ipv4_parse(s, "1.2.3.4", &parsed) == 0);
    const char* invalid[] = {"256.1.1.1", "1.2.3", "1.2.3.4.5",
                             "01.2.3.4", "1.2.3.-4", "1.2.3.4 ",
                             " 1.2.3.4", "1..3.4", "", "a.b.c.d"};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        parsed.octet[0] = 9;
        assert(ipv4_parse(s, invalid[i], &parsed) == -1);
        assert(parsed.octet[0] == 9); /* untouched */
    }
    assert(ipv4_configure(s, "10.0.0.9", NULL, NULL) == 0);
    assert(s->address.octet[0] == 10 && s->netmask.octet[0] == 0);
    assert(s->dhcp_enabled == 1); /* declaration preserved */
    assert(ipv4_dhcp_request(s) == IPV4_ERR_UNSUPPORTED);
    for (int i = 0; i < 200; i++) ipv4_run(s);
    assert(s->address.octet[0] == 10);
}

static void test_ipv6(void) {
    ipv6_init(ipv6_module_state());
    IPv6State* s = ipv6_module_state();
    IPv6ConfigureMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.address, "2001:db8::1");
    strcpy(good.gateway, "fe80::1");
    good.link_local = 0;
    Message msg = notify(&good, sizeof(good));
    assert(ipv6_handle_message(&msg) == 0);
    assert(s->address.octet[0] == 0x2001 && s->address.octet[1] == 0x0db8);
    assert(s->address.octet[7] == 1 && s->link_local == 0);
    assert(s->gateway.octet[0] == 0xfe80);

    IPv6ConfigureMsg bad = good;
    strcpy(bad.address, "fe80::2");
    bad.link_local = 0; /* inconsistent with fe80::/10 */
    msg = notify(&bad, sizeof(bad));
    assert(ipv6_handle_message(&msg) == -1);
    assert(s->address.octet[0] == 0x2001);
    bad = good;
    strcpy(bad.gateway, "not::valid::addr");
    msg = notify(&bad, sizeof(bad));
    assert(ipv6_handle_message(&msg) == -1);
    assert(s->gateway.octet[0] == 0xfe80);

    IPv6Address parsed;
    assert(ipv6_parse(s, "::", &parsed) == 0);
    assert(parsed.octet[0] == 0 && parsed.octet[7] == 0);
    assert(ipv6_parse(s, "::1", &parsed) == 0 && parsed.octet[7] == 1);
    assert(ipv6_parse(s, "1:2:3:4:5:6:7:8", &parsed) == 0);
    assert(parsed.octet[7] == 8);
    const char* invalid[] = {"1:2:3", "1::2::3", "12345::", "gggg::1",
                             ":1:2:3:4:5:6:7", "1:2:3:4:5:6:7:",
                             "1:2:3:4:5:6:7:8:9", "1:2:3:4:5:6:7::8",
                             "::ffff:1.2.3.4", "", "fe80::1 "};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        parsed.octet[0] = 9;
        assert(ipv6_parse(s, invalid[i], &parsed) == -1);
        assert(parsed.octet[0] == 9);
    }
    assert(ipv6_configure(s, "fe80::abcd", NULL) == 0);
    assert(s->link_local == 1 && s->gateway.octet[0] == 0);
    assert(ipv6_generate_link_local(s, "00:00:00:00:00:00") ==
           IPV6_ERR_UNSUPPORTED);
    for (int i = 0; i < 200; i++) ipv6_run(s);
    assert(s->address.octet[0] == 0xfe80 && s->link_local == 1);
}

int main(void) {
    test_network();
    test_networks();
    test_internet();
    test_ip();
    test_ipv4();
    test_ipv6();
    printf("network handler tests passed\n");
    return 0;
}
