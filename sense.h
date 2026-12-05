#ifndef SENSE_H
#define SENSE_H

#include "module.h"
#include <stdbool.h>
#include <time.h>

typedef struct {
    float value;
    long timestamp;
} SenseState;

void sense_init(void* state);
void sense_run(void* state);
void sense_cleanup(void* state);

void sense_update_value(float value);
SenseState* sense_module_state(void);
Module* sense_module(void);

#endif
