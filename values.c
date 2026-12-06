#include "values.h"
#include <stdio.h>

void values_init(void* state) {
    ValuesState* as = (ValuesState*)state;
    as->a = 0; as->b = 0;
    as->last_access = 0;
}

void values_run(void* state) {
    ValuesState* as = (ValuesState*)state;

    values_set_ab(as, 10, 20);
    printf("[values] a,b: a=%d b=%d (raw[0]=%d raw[1]=%d)\n",
           as->a, as->b, as->raw[0], as->raw[1]);

    values_set_xy(as, 99, 88);
    printf("[values] x,y: x=%d y=%d (same memory as a,b)\n",
           as->x, as->y);
    printf("[values] after xy set — a=%d b=%d (overlaid)\n",
           as->a, as->b);
}

void values_cleanup(void* state) {
    (void)state;
}

int values_set_ab(ValuesState* as, int a, int b) {
    if (!as) return -1;
    as->a = a; as->b = b;
    as->last_access = 0;
    return 0;
}

int values_set_xy(ValuesState* as, int x, int y) {
    if (!as) return -1;
    as->x = x; as->y = y;
    as->last_access = 1;
    return 0;
}

int values_get_raw(ValuesState* as, int index) {
    if (!as || index < 0 || index > 1) return -1;
    return as->raw[index];
}

static ValuesState state = {0};

ValuesState* values_module_state(void) {
    return &state;
}

Module* values_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "values", &state,
                      values_init, values_run, values_cleanup);
    }
    return &m;
}
