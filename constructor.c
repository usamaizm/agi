#include "constructor.h"
#include "context.h"
#include <stdlib.h>

static ConstructorState state = {0};

void constructor_init(void* s) {
    ConstructorState* c = (ConstructorState*)s;
    c->registration_count = 0;
    c->auto_registered = 0;
    c->order_index = 0;
}

void constructor_run(void* s) {
    ConstructorState* c = (ConstructorState*)s;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;
    if (c->registration_count > 0 && rand() % 100 < 10) {
        c->auto_registered = 1;
        emit_action(ctx, ACTION_REWARD, 0.05f, 0);
    }
}

void constructor_cleanup(void* s) {
    ConstructorState* c = (ConstructorState*)s;
    c->registration_count = 0;
    c->auto_registered = 0;
}

void constructor_auto_register(void) {
    state.auto_registered = 1;
    state.order_index = state.registration_count;
    state.registration_count++;
}

int constructor_get_count(void) {
    return state.registration_count;
}

ConstructorState* constructor_module_state(void) {
    return &state;
}

Module* constructor_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "constructor", &state, constructor_init, constructor_run, constructor_cleanup);
    }
    return &m;
}

#ifdef __GNUC__
__attribute__((constructor)) static void constructor_first(void) {
    constructor_auto_register();
}

__attribute__((constructor)) static void constructor_second(void) {
    constructor_auto_register();
}
#endif
