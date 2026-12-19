#include "constructor.h"

#include <limits.h>
#include <string.h>

static ConstructorState state = {0};

void constructor_init(void* s) {
    ConstructorState* c = (ConstructorState*)s;
    if (c) memset(c, 0, sizeof(*c));
}

void constructor_run(void* s) {
    /* Ticking registers nothing. */
    (void)s;
}

void constructor_cleanup(void* s) {
    constructor_init(s);
}

void constructor_auto_register(void) {
    if (state.registration_count < 0 ||
        state.registration_count >= INT_MAX) {
        return;
    }
    state.auto_registered = 1;
    state.order_index = state.registration_count;
    state.registration_count++;
}

int constructor_get_count(void) {
    return state.registration_count;
}

int constructor_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ConstructorReportMsg)) {
        return -1;
    }
    ConstructorReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.registration_count < 0 ||
        (payload.auto_registered != 0 &&
         payload.auto_registered != 1) ||
        payload.auto_registered !=
            (payload.registration_count > 0) ||
        payload.order_index < 0 ||
        (payload.registration_count == 0 &&
         payload.order_index != 0) ||
        (payload.registration_count > 0 &&
         payload.order_index >= payload.registration_count)) {
        return -1;
    }
    state.registration_count = payload.registration_count;
    state.auto_registered = payload.auto_registered;
    state.order_index = payload.order_index;
    return 0;
}

ConstructorState* constructor_module_state(void) {
    return &state;
}

Module* constructor_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "constructor", &state, constructor_init,
                      constructor_run, constructor_cleanup);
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
