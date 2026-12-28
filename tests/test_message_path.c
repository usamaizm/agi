#include "kernel.h"
#include "reactor.h"
#include "router.h"
#include "sensors.h"
#include "working_memory.h"
#include "event_bus.h"
#include "episodic_memory.h"
#include "protocols.h"
#include "port.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* End-to-end proof of the first real message path (issue #12):
 * a sensor reading change travels sensors_run -> port_send ->
 * kernel_poll_once -> working_memory_handle_message -> wm_add_chunk.
 * Also covers the MSG_REQUEST "remember this" convention and that
 * unknown message types are absorbed without handler failures. */

static float test_reading = 0.0f;

static float test_read(void* ctx) {
    (void)ctx;
    return test_reading;
}

static int client_responses = 0;
static uintptr_t client_corr = 0;
static char client_response_payload[64] = {0};
static int client_notifies = 0;
static char client_notify_payload[64] = {0};

static int client_handler(const Message* msg) {
    if (msg->type == MSG_RESPONSE) {
        client_responses++;
        client_corr = msg->user_data;
        size_t n = msg->size < sizeof(client_response_payload) - 1
                       ? msg->size : sizeof(client_response_payload) - 1;
        memcpy(client_response_payload, msg->data, n);
        client_response_payload[n] = '\0';
    } else if (msg->type == MSG_NOTIFY) {
        client_notifies++;
        size_t n = msg->size < sizeof(client_notify_payload) - 1
                       ? msg->size : sizeof(client_notify_payload) - 1;
        memcpy(client_notify_payload, msg->data, n);
        client_notify_payload[n] = '\0';
    }
    return 0;
}

static WMChunk* find_chunk(WorkingMemory* wm, const char* name) {
    for (int i = 0; i < wm->chunk_count; i++) {
        if (strcmp(wm->chunks[i].name, name) == 0) return &wm->chunks[i];
    }
    return NULL;
}

int main(void) {
    /* A missing module state must not crash its initializer. */
    working_memory_init(NULL);
    assert(kernel_init() == 0);

    KernelModule sensors_mod = {0};
    sensors_mod.run_autonomous = sensors_run;
    assert(kernel_register_module("sensors", &sensors_mod) >= 0);
    kernel_set_module_state("sensors", sensors_module_state());

    KernelModule wm_mod = {0};
    wm_mod.run_autonomous = working_memory_run;
    wm_mod.handle_message = working_memory_handle_message;
    assert(kernel_register_module("working_memory", &wm_mod) >= 0);
    kernel_set_module_state("working_memory", working_memory_module_state());

    sensors_init(sensors_module_state());
    working_memory_init(working_memory_module_state());
    router_init(router_module_state());
    WorkingMemory* wm = working_memory_module_state();
    assert(wm_count(wm) == 0);

    /* Router in the send path (issue #12): declare the sensor path,
     * explicitly deny system MSG_ERROR, leave the rest undeclared. */
    RouterState* router = router_module_state();
    assert(router_allow(router, "sensors", "working_memory", "MSG_NOTIFY", 1, 0) == 0);
    assert(router_allow(router, "system", "working_memory", "MSG_ERROR", 0, 0) == 1);

    /* A controllable sensor, subscribed by working_memory's port. */
    assert(sensor_register("test_gauge", 200, test_read, NULL) == AGI_OK);
    int sid = sensor_id_by_name("test_gauge");
    assert(sid > 0);
    assert(sensor_subscribe(sid, kernel_get_port("working_memory"), 0.5f) == AGI_OK);

    /* Reading changes 0 -> 3: one MSG_NOTIFY, one chunk. */
    test_reading = 3.0f;
    sensors_run(sensors_module_state());
    assert(kernel_poll_once(0) == 0);
    assert(wm_count(wm) == 1);
    WMChunk* chunk = find_chunk(wm, "sensor:sensors");
    assert(chunk != NULL);
    assert(chunk->access_count == 1);
    assert(chunk->activation > 0.5f && chunk->activation < 1.0f);

    /* No change: no message, no new access. */
    sensors_run(sensors_module_state());
    assert(kernel_poll_once(0) == 0);
    assert(wm_count(wm) == 1);
    assert(find_chunk(wm, "sensor:sensors")->access_count == 1);

    /* Change beyond threshold: second delivery, same chunk refreshed. */
    test_reading = 1.0f;
    sensors_run(sensors_module_state());
    assert(kernel_poll_once(0) == 0);
    assert(wm_count(wm) == 1);
    assert(find_chunk(wm, "sensor:sensors")->access_count == 2);

    /* MSG_REQUEST string payload: "remember this". */
    assert(kernel_send(-1, "working_memory", "hello world",
                       sizeof("hello world"), MSG_REQUEST) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(wm_count(wm) == 2);
    assert(find_chunk(wm, "hello world") != NULL);

    /* Deny-drop flip (lane AN): an explicit blocking deny drops
     * the message before enqueue — send fails, nothing queued,
     * handler never sees it, denial counted. Direct port_send
     * passes the same gate. */
    const SupervisedModule* sup = reactor_supervision_for("working_memory");
    assert(sup != NULL);
    long handler_calls_before = sup->handler_calls;
    assert(kernel_send(-1, "working_memory", "x", sizeof("x"), MSG_ERROR) == -1);
    assert(port_send(get_port_manager(), -1, kernel_get_port("working_memory"),
                     "x", sizeof("x"), MSG_ERROR) == -1);
    assert(port_available(get_port_manager(),
                          kernel_get_port("working_memory")) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(wm_count(wm) == 2);
    assert(sup->handler_calls == handler_calls_before);
    assert(sup->handler_failures == 0);

    /* Advisory deny never blocks: delivered and absorbed. */
    assert(router_allow(router, "system", "working_memory",
                        "MSG_BROADCAST", 0, 1) >= 0);
    assert(kernel_send(-1, "working_memory", "note", sizeof("note"),
                       MSG_BROADCAST) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(sup->handler_calls == handler_calls_before + 1);
    assert(wm_count(wm) == 2);

    /* Remote ingress is judged by its authenticated source, not
     * as "system": the system MSG_ERROR deny does not drop it,
     * but an explicit deny naming the remote source does. */
    assert(kernel_send_remote_typed("remote_peer", "principal-1",
                                    "working_memory", "remote-x",
                                    sizeof("remote-x"), MSG_ERROR, 0) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(sup->handler_calls == handler_calls_before + 2);
    assert(router_allow(router, "remote_peer", "working_memory",
                        "MSG_NOTIFY", 0, 0) >= 0);
    assert(kernel_send_remote_typed("remote_peer", "principal-1",
                                    "working_memory", "remote-note",
                                    sizeof("remote-note"), MSG_NOTIFY, 0) == -1);
    assert(port_available(get_port_manager(),
                          kernel_get_port("working_memory")) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(sup->handler_calls == handler_calls_before + 2);
    assert(sup->handler_failures == 0);

    /* Router verdicts: sensor sends allowed by rule, the system
     * MSG_REQUEST undeclared (still delivered — default-deny is
     * not flipped), explicit denies dropped and counted. */
    const KernelStats* stats = kernel_get_stats();
    assert(stats->router_allowed >= 2);     /* two sensor deliveries */
    assert(stats->router_undeclared >= 1);  /* system MSG_REQUEST */
    assert(stats->router_denied == 3);      /* 2 local + 1 remote deny */

    /* Drop counter: a full queue refuses sends and counts them
     * (plumbing; previously silent). Drain first, then fill. */
    assert(kernel_poll_once(0) == 0);
    int wm_port = kernel_get_port("working_memory");
    assert(port_dropped(get_port_manager(), wm_port) == 0);
    int filled = 0;
    while (kernel_send(-1, "working_memory", "filler", sizeof("filler"),
                       MSG_REQUEST) == 0) {
        filled++;
        assert(filled <= MAX_MESSAGES);
    }
    assert(filled == MAX_MESSAGES);
    assert(port_dropped(get_port_manager(), wm_port) == 1);
    assert(port_dropped(get_port_manager(), -1) == -1);
    assert(kernel_poll_once(0) == 0);       /* drain for clean exit */

    /* Protocols (docs/PROTOCOLS.md): request/response with
     * correlation ids, and the event-bus pub/sub bridge. */
    KernelModule bus_mod = {0};
    bus_mod.handle_message = event_bus_handle_message;
    assert(kernel_register_module("event_bus", &bus_mod) >= 0);
    event_bus_init(event_bus_module_state());

    KernelModule episodic_mod = {0};
    episodic_mod.handle_message = episodic_memory_handle_message;
    int episodic_port = kernel_register_module("episodic_memory", &episodic_mod);
    assert(episodic_port >= 0);
    episodic_memory_init(episodic_memory_module_state());
    assert(event_bus_subscribe(event_bus_module_state(), episodic_port) == 0);
    assert(router_allow(router, "event_bus", "episodic_memory", "MSG_NOTIFY", 1, 0) >= 0);

    KernelModule client_mod = {0};
    client_mod.handle_message = client_handler;
    int client_port = kernel_register_module("test_client", &client_mod);
    assert(client_port >= 0);
    assert(event_bus_subscribe(event_bus_module_state(), client_port) == 0);
    assert(event_bus_subscribe(event_bus_module_state(),
                               kernel_get_port("event_bus")) == -1);  /* no self-loop */

    assert(proto_request(client_port, "working_memory", "remember-me",
                         sizeof("remember-me"), 42) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(find_chunk(wm, "remember-me") != NULL);
    assert(client_responses == 1);
    assert(client_corr == 42);
    assert(strcmp(client_response_payload, "remember-me") == 0);

    /* The store published MEMORY_STORED; the bus notified us. */
    const EventBusEvent* latest = event_bus_latest(event_bus_module_state());
    assert(latest != NULL);
    assert(latest->type == EVENT_BUS_MEMORY_STORED);
    assert(strcmp(latest->source, "working_memory") == 0);
    assert(strcmp(latest->payload, "remember-me") == 0);
    assert(client_notifies >= 1);
    assert(strcmp(client_notify_payload, "remember-me") == 0);

    /* WM store -> bus event -> subscriber queue -> episode state. */
    EpisodicMemoryState* episodic = episodic_memory_module_state();
    assert(episodic_memory_count(episodic) == 1);
    const EpisodicMemoryEntry* episode = episodic_memory_latest(episodic);
    assert(episode != NULL);
    assert(strcmp(episode->source, "event_bus") == 0);
    assert(strcmp(episode->event, "remember-me") == 0);
    assert(episode->significance == 0.5f);

    /* Fabric -> bus: MSG_ERROR becomes ERROR_RAISED. */
    assert(kernel_send(-1, "event_bus", "boom", sizeof("boom"), MSG_ERROR) == 0);
    assert(kernel_poll_once(0) == 0);
    latest = event_bus_latest(event_bus_module_state());
    assert(latest != NULL);
    assert(latest->type == EVENT_BUS_ERROR_RAISED);
    assert(strcmp(latest->payload, "boom") == 0);

    /* Malformed notifications and a full bounded episode store fail
     * explicitly and never record truncated or partial content. */
    int episode_count_before = episodic_memory_count(episodic);
    Message malformed = {0};
    malformed.type = MSG_NOTIFY;
    malformed.size = 3;
    memcpy(malformed.data, "bad", 3);
    assert(episodic_memory_handle_message(&malformed) == -1);
    assert(episodic_memory_count(episodic) == episode_count_before);

    while (episodic_memory_count(episodic) < EPISODIC_MEMORY_MAX_EPISODES) {
        assert(episodic_memory_record(episodic, "test", "filler", 0.1f) > 0);
    }
    Message overflow = {0};
    overflow.type = MSG_NOTIFY;
    overflow.size = sizeof("overflow");
    memcpy(overflow.data, "overflow", sizeof("overflow"));
    assert(episodic_memory_handle_message(&overflow) == -1);
    assert(episodic_memory_count(episodic) == EPISODIC_MEMORY_MAX_EPISODES);

    kernel_shutdown();
    printf("test_message_path: OK\n");
    return 0;
}
