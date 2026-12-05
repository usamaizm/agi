#include "anonymous_struct.h"
#include <stdio.h>
#include <string.h>

void anonymous_struct_init(void* state) {
    AnonymousStructState* ass = (AnonymousStructState*)state;
    ass->value.i = 0;
    ass->last_field = 0;
    ass->conversions = 0;
}

void anonymous_struct_run(void* state) {
    AnonymousStructState* ass = (AnonymousStructState*)state;

    anonymous_struct_set_int(ass, 42);
    printf("[anonymous_struct] as int: %d\n", anonymous_struct_get_int(ass));
    printf("[anonymous_struct] raw bytes: %02x %02x %02x %02x\n",
           ass->value.bytes[0], ass->value.bytes[1],
           ass->value.bytes[2], ass->value.bytes[3]);

    anonymous_struct_set_float(ass, 3.14f);
    printf("[anonymous_struct] as float: %.2f\n", anonymous_struct_get_float(ass));

    printf("[anonymous_struct] %d type conversions\n", ass->conversions);
}

void anonymous_struct_cleanup(void* state) {
    (void)state;
}

void anonymous_struct_set_int(AnonymousStructState* ass, int i) {
    if (!ass) return;
    ass->value.i = i;
    ass->last_field = 0;
    ass->conversions++;
}

void anonymous_struct_set_float(AnonymousStructState* ass, float f) {
    if (!ass) return;
    ass->value.f = f;
    ass->last_field = 1;
    ass->conversions++;
}

int anonymous_struct_get_int(AnonymousStructState* ass) {
    return ass ? ass->value.i : 0;
}

float anonymous_struct_get_float(AnonymousStructState* ass) {
    return ass ? ass->value.f : 0.0f;
}

int anonymous_struct_conversions(AnonymousStructState* ass) {
    return ass ? ass->conversions : 0;
}

static AnonymousStructState state = {0};

AnonymousStructState* anonymous_struct_module_state(void) {
    return &state;
}

Module* anonymous_struct_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "anonymous_struct", &state,
                      anonymous_struct_init, anonymous_struct_run, anonymous_struct_cleanup);
    }
    return &m;
}
