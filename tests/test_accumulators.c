#include "accumulators.h"
#include "clock.h"
#include "port.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>

static int feq(float a, float b, float eps) { return fabsf(a - b) <= eps; }

static void busy_wait_ms(int64_t ms) {
    int64_t start = clock_now_ms();
    while (clock_now_ms() - start < ms) { }
}

int main(void) {
    accumulators_init(accumulators_module_state());
    PortManager* pm = get_port_manager();
    port_manager_init(pm);
    int port = port_create(pm, "test_acc_target");
    assert(port >= 0);

    /* create/add/clamp/error */
    assert(accumulator_create("load", 0.0f, 0.0f, 0.0f, 10.0f) == AGI_OK);
    assert(accumulator_create("load", 0.0f, 0.0f, 0.0f, 10.0f) == AGI_ERR_STATE);   /* duplicate */
    accumulator_add("load", 3.0f);
    assert(feq(accumulator_get("load"), 3.0f, 0.001f));
    accumulator_add("load", 100.0f);
    assert(feq(accumulator_get("load"), 10.0f, 0.001f));    /* clamped to max */
    accumulator_add("load", -100.0f);
    assert(feq(accumulator_get("load"), 0.0f, 0.001f));     /* clamped to min */
    assert(feq(accumulator_error("load"), 0.0f, 0.001f));   /* setpoint 0 - value 0 */

    /* leak relaxes toward setpoint (tau = 20 ms; wait 10 tau) */
    assert(accumulator_create("temp", 5.0f, 0.05f, 0.0f, 10.0f) == AGI_OK);
    accumulator_add("temp", -5.0f);   /* initial value = setpoint 5 -> 0 */
    assert(feq(accumulator_get("temp"), 0.0f, 0.01f));
    busy_wait_ms(200);
    assert(feq(accumulator_get("temp"), 5.0f, 0.05f));
    assert(feq(accumulator_error("temp"), 0.0f, 0.05f));

    /* threshold: notify once per upward crossing, re-arm below */
    assert(accumulator_create("alarm", 0.0f, 0.0f, 0.0f, 100.0f) == AGI_OK);
    assert(accumulator_on_threshold("alarm", 50.0f, port) == AGI_OK);
    accumulator_add("alarm", 60.0f);
    accumulators_run(accumulators_module_state());
    assert(port_available(pm, port) == 1);
    Message msg;
    assert(port_receive(pm, port, &msg) == 0);
    assert(msg.type == MSG_NOTIFY);
    accumulators_run(accumulators_module_state());
    assert(port_available(pm, port) == 0);   /* latched: no repeat */
    accumulator_add("alarm", -60.0f);
    accumulators_run(accumulators_module_state());   /* falls below: re-arm */
    accumulator_add("alarm", 60.0f);
    accumulators_run(accumulators_module_state());
    assert(port_available(pm, port) == 1);   /* fired again */
    assert(port_receive(pm, port, &msg) == 0);

    /* watchdog: silence is the alarm */
    assert(accumulator_create("heartbeat", 0.0f, 0.0f, 0.0f, 1.0f) == AGI_OK);
    assert(accumulator_watchdog("heartbeat", 30, port) == AGI_OK);
    accumulator_add("heartbeat", 0.0f);   /* a zero-delta add still feeds */
    accumulators_run(accumulators_module_state());
    assert(port_available(pm, port) == 0);
    busy_wait_ms(50);
    accumulators_run(accumulators_module_state());
    assert(port_available(pm, port) == 1);
    assert(port_receive(pm, port, &msg) == 0);
    assert(msg.type == MSG_ERROR);

    /* PID converges on a synthetic first-order plant */
    assert(accumulator_create("plant", 10.0f, 0.0f, -100.0f, 100.0f) == AGI_OK);
    float plant = 0.0f;
    int64_t now = clock_now_ms();
    for (int i = 0; i < 200; i++) {
        accumulator_add("plant", plant - accumulator_get("plant"));   /* sync measurement */
        float u = accumulator_pid("plant", 0.5f, 0.1f, 0.0f, now + (int64_t)i * 100);
        plant += u * 0.1f;
        if (plant > 100.0f) plant = 100.0f;
        if (plant < -100.0f) plant = -100.0f;
    }
    assert(fabsf(plant - 10.0f) < 1.5f);

    port_manager_destroy(pm);
    printf("test_accumulators: OK\n");
    return 0;
}
