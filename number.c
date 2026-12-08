#include "number.h"
#include <string.h>
#include "context.h"

void number_init(void* state) {
    NumberState* ns = (NumberState*)state;
    *ns = (NumberState){
        .type = 0,
        .value = { .i = 0 },
        .convert_count = 0
    };
    strncpy(ns->label, "number", sizeof(ns->label) - 1);
    ns->label[sizeof(ns->label) - 1] = '\0';
}

void number_run(void* state) {
    NumberState* ns = (NumberState*)state;
    if (!ns) return;
    if (ns->convert_count > 0 && ns->type == 1) {
        context_add_reward(0.1f, 0);
    }
}

void number_cleanup(void* state) {
    (void)state;
}

void number_set_int(NumberState* ns, int val) {
    if (!ns) return;
    ns->type = 0;
    ns->value.i = val;
}

void number_set_float(NumberState* ns, float val) {
    if (!ns) return;
    ns->type = 1;
    ns->value.f = val;
}

int number_get_int(NumberState* ns) {
    if (!ns) return 0;
    if (ns->type == 0) return ns->value.i;
    ns->convert_count++;
    return (int)ns->value.f;
}

float number_get_float(NumberState* ns) {
    if (!ns) return 0.0f;
    if (ns->type == 1) return ns->value.f;
    ns->convert_count++;
    return (float)ns->value.i;
}

int number_get_type(NumberState* ns) {
    return ns ? ns->type : 0;
}

static NumberState number_state = {0};

NumberState* number_module_state(void) {
    return &number_state;
}

Module* number_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "number", &number_state, number_init, number_run, number_cleanup);
    }
    return &m;
}
