#ifndef SENSORS_H
#define SENSORS_H

#include "sensor.h"
#include "module.h"


typedef struct {
    Sensor sensors[8];
    int count;
} SensorsState;

void sensors_init(void* state);
void sensors_run(void* state);
void sensors_cleanup(void* state);

SensorsState* sensors_module_state(void);
Module* sensors_module(void);

#endif
