#include "sensors.h"
#include "sense.h"
#include "module.h"
#include <stdlib.h>
#include <time.h>

static SensorsState sensors_state = {0};
static Module m = {0};

static float rand01(void) { return (float)rand() / (float)RAND_MAX; }

void sensors_init(void* state) {
    (void)state;
    srand((unsigned)time(NULL));
    
    sensors_state.count = 3;
    sensors_state.sensors[0] = (Sensor){1, "camera_front", 0, 0.0f, 0};
    sensors_state.sensors[1] = (Sensor){2, "lidar_top", 1, 0.0f, 0};
    sensors_state.sensors[2] = (Sensor){3, "gyro", 2, 0.0f, 0};
}

void sensors_run(void* state) {
    (void)state;
    float sum = 0.0f;
    for (int i = 0; i < sensors_state.count; i++) {
        float v = rand01();
        sensors_state.sensors[i].value = v;
        sensors_state.sensors[i].last_updated = time(NULL);
        sum += v;
    }
    float avg = sensors_state.count ? (sum / sensors_state.count) : 0.0f;
    
    sense_update_value(avg);
    
    SystemContext* ctx = agi_context();
    if (ctx && avg > 0.7f) {
        emit_action(ctx, 1, avg * 0.2f, 60);
    }
}

void sensors_cleanup(void* state) {
    (void)state;
}

SensorsState* sensors_module_state(void) {
    return &sensors_state;
}

Module* sensors_module(void) {
    static int initialized = 0;
    if (!initialized) {
        module_create(&m, "sensors", &sensors_state, sensors_init, sensors_run, sensors_cleanup);
        initialized = 1;
    }
    return &m;
}
