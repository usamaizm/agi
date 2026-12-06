#include "kernel.h"
#include "reactor.h"
#include "router.h"
#include "sensors.h"
#include "working_memory.h"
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

static WMChunk* find_chunk(WorkingMemory* wm, const char* name) {
    for (int i = 0; i < wm->chunk_count; i++) {
        if (strcmp(wm->chunks[i].name, name) == 0) return &wm->chunks[i];
    }
    return NULL;
}

int main(void) {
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

    /* Unknown type: absorbed, not a handler failure. The send is
     * explicitly denied by rule, yet still delivered during
     * migration (NERVOUS_SYSTEM.md §4.6) — and counted. */
    assert(kernel_send(-1, "working_memory", "x", sizeof("x"), MSG_ERROR) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(wm_count(wm) == 2);
    const SupervisedModule* sup = reactor_supervision_for("working_memory");
    assert(sup != NULL);
    assert(sup->handler_calls >= 4);
    assert(sup->handler_failures == 0);

    /* Router verdicts: sensor sends allowed by rule, the system
     * MSG_REQUEST undeclared (delivered anyway), MSG_ERROR denied. */
    const KernelStats* stats = kernel_get_stats();
    assert(stats->router_allowed >= 2);     /* two sensor deliveries */
    assert(stats->router_undeclared >= 1);  /* system MSG_REQUEST */
    assert(stats->router_denied == 1);      /* system MSG_ERROR */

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

    kernel_shutdown();
    printf("test_message_path: OK\n");
    return 0;
}
