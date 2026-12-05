#include "anonymous_structs.h"
#include <stdio.h>

void anonymous_structs_init(void* state) {
    AnonymousStructsState* as = (AnonymousStructsState*)state;
    as->a = 0; as->b = 0;
    as->last_access = 0;
}

void anonymous_structs_run(void* state) {
    AnonymousStructsState* as = (AnonymousStructsState*)state;

    anonymous_structs_set_ab(as, 10, 20);
    printf("[anonymous_structs] a,b: a=%d b=%d (raw[0]=%d raw[1]=%d)\n",
           as->a, as->b, as->raw[0], as->raw[1]);

    anonymous_structs_set_xy(as, 99, 88);
    printf("[anonymous_structs] x,y: x=%d y=%d (same memory as a,b)\n",
           as->x, as->y);
    printf("[anonymous_structs] after xy set — a=%d b=%d (overlaid)\n",
           as->a, as->b);
}

void anonymous_structs_cleanup(void* state) {
    (void)state;
}

int anonymous_structs_set_ab(AnonymousStructsState* as, int a, int b) {
    if (!as) return -1;
    as->a = a; as->b = b;
    as->last_access = 0;
    return 0;
}

int anonymous_structs_set_xy(AnonymousStructsState* as, int x, int y) {
    if (!as) return -1;
    as->x = x; as->y = y;
    as->last_access = 1;
    return 0;
}

int anonymous_structs_get_raw(AnonymousStructsState* as, int index) {
    if (!as || index < 0 || index > 1) return -1;
    return as->raw[index];
}

static AnonymousStructsState state = {0};

AnonymousStructsState* anonymous_structs_module_state(void) {
    return &state;
}

Module* anonymous_structs_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "anonymous_structs", &state,
                      anonymous_structs_init, anonymous_structs_run, anonymous_structs_cleanup);
    }
    return &m;
}
