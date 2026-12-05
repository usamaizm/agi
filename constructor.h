#ifndef CONSTRUCTOR_H
#define CONSTRUCTOR_H

#include "module.h"

typedef struct {
    int registration_count;
    int auto_registered;
    int order_index;
} ConstructorState;

void constructor_init(void* state);
void constructor_run(void* state);
void constructor_cleanup(void* state);

void constructor_auto_register(void);
int constructor_get_count(void);

ConstructorState* constructor_module_state(void);
Module* constructor_module(void);

#endif
