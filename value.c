#include "value.h"
#include <stdio.h>
#include <string.h>

void value_init(void* state) {
    ValueState* ass = (ValueState*)state;
    ass->value.i = 0;
    ass->last_field = 0;
    ass->conversions = 0;
}

void value_run(void* state) {
    ValueState* ass = (ValueState*)state;

    value_set_int(ass, 42);
    printf("[value] as int: %d\n", value_get_int(ass));
    printf("[value] raw bytes: %02x %02x %02x %02x\n",
           ass->value.bytes[0], ass->value.bytes[1],
           ass->value.bytes[2], ass->value.bytes[3]);

    value_set_float(ass, 3.14f);
    printf("[value] as float: %.2f\n", value_get_float(ass));

    printf("[value] %d type conversions\n", ass->conversions);
}

void value_cleanup(void* state) {
    (void)state;
}

void value_set_int(ValueState* ass, int i) {
    if (!ass) return;
    ass->value.i = i;
    ass->last_field = 0;
    ass->conversions++;
}

void value_set_float(ValueState* ass, float f) {
    if (!ass) return;
    ass->value.f = f;
    ass->last_field = 1;
    ass->conversions++;
}

int value_get_int(ValueState* ass) {
    return ass ? ass->value.i : 0;
}

float value_get_float(ValueState* ass) {
    return ass ? ass->value.f : 0.0f;
}

int value_conversions(ValueState* ass) {
    return ass ? ass->conversions : 0;
}

static ValueState value_state = {0};

ValueState* value_module_state(void) {
    return &value_state;
}

Module* value_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "value", &value_state,
                      value_init, value_run, value_cleanup);
    }
    return &m;
}
