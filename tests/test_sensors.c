#include "sensors.h"
#include "accumulators.h"
#include "port.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static float fake_value = 0.0f;
static float fake_read(void* ctx) {
    (void)ctx;
    return fake_value;
}

static int feq(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    PortManager* pm = get_port_manager();
    port_manager_init(pm);
    int port = port_create(pm, "test_sensor_target");
    assert(port >= 0);

    accumulators_init(accumulators_module_state());
    sensors_init(sensors_module_state());
    SensorsState* ss = sensors_module_state();
    /* 3 legacy seeds (no source) + port_queue_depth + process_rss_kb
     * + port_drops_total */
    assert(ss->count == 6);

    /* unattached legacy sensor: honest staleness, no fabricated value */
    float v;
    int64_t ts;
    float precision;
    assert(sensor_read(1, &v, &ts, &precision) == AGI_ERR_STATE);
    assert(v == 0.0f && ts == 0 && precision == 0.0f);

    /* register a real (test) source */
    assert(sensor_register("fake", 200, fake_read, NULL) == AGI_OK);
    assert(ss->count == 7);
    int fake_id = ss->sensors[6].id;
    fake_value = 0.42f;
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_OK);
    assert(feq(v, 0.42f, 0.001f));
    assert(ts > 0);
    assert(feq(precision, 1.0f, 0.001f));

    /* unknown id */
    assert(sensor_read(9999, &v, &ts, &precision) == AGI_ERR_NOT_FOUND);

    /* subscription: notify only past the change threshold */
    assert(sensor_subscribe(fake_id, port, 0.1f) == AGI_OK);
    fake_value = 0.45f;   /* change 0.03 < 0.1: no message */
    sensors_run(sensors_module_state());
    assert(port_available(pm, port) == 0);
    fake_value = 0.60f;   /* change 0.18 >= 0.1: notify */
    sensors_run(sensors_module_state());
    assert(port_available(pm, port) == 1);
    Message msg;
    assert(port_receive(pm, port, &msg) == 0);
    assert(msg.type == MSG_NOTIFY);
    assert(msg.size == sizeof(float));
    float delivered;
    memcpy(&delivered, msg.data, sizeof(delivered));
    assert(feq(delivered, 0.60f, 0.001f));

    /* value tracks the source, not rand() */
    fake_value = 0.60f;
    sensors_run(sensors_module_state());
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_OK);
    assert(feq(v, 0.60f, 0.001f));

    /* built-in queue-depth sensor reports the real queue */
    int qid = -1;
    for (int i = 0; i < ss->count; i++) {
        if (strcmp(ss->sensors[i].name, "port_queue_depth") == 0) qid = ss->sensors[i].id;
    }
    assert(qid > 0);
    assert(sensor_read(qid, &v, &ts, &precision) == AGI_OK);
    assert(v >= 0.0f);

    /* homeostatic twin: the fake sensor's accumulator tracks its
     * reading after a run (leak over ~0ms is negligible here) */
    assert(accumulator_find("fake") != NULL);
    fake_value = 0.60f;
    sensors_run(sensors_module_state());
    assert(feq(accumulator_get("fake"), 0.60f, 0.01f));

    /* port_drops_total: force a drop on the target port, then the
     * built-in reports it */
    int did = -1;
    for (int i = 0; i < ss->count; i++) {
        if (strcmp(ss->sensors[i].name, "port_drops_total") == 0) did = ss->sensors[i].id;
    }
    assert(did > 0);
    float one = 1.0f;
    for (int i = 0; i < MAX_MESSAGES + 1; i++) {
        port_send(pm, -1, port, &one, sizeof(one), MSG_NOTIFY);
    }
    assert(port_dropped(pm, port) >= 1);
    sensors_run(sensors_module_state());
    assert(sensor_read(did, &v, &ts, &precision) == AGI_OK);
    assert(v >= 1.0f);

    port_manager_destroy(pm);
    printf("test_sensors: OK\n");
    return 0;
}
