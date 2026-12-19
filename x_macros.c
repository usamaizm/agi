#include "x_macros_module.h"
#include "module_registry.h"
#include <stdio.h>
#include <string.h>

static XMacrosState state = {0};

void x_macros_init(void* state) {
    XMacrosState* xs = (XMacrosState*)state;
    if (!xs) return;
    memset(xs, 0, sizeof(*xs));
    xs->module_count = MOD_COUNT;
}

void x_macros_run(void* state) {
    XMacrosState* xs = (XMacrosState*)state;
    if (!xs) return;

    printf("[x_macros] Total modules: %d\n", xs->module_count);

    int pos = 0;
    #define MODULE_ENTRY(ptok, runfn) do { \
        if (pos < (int)sizeof(xs->last_list) - 1) { \
            int n = snprintf(xs->last_list + pos, sizeof(xs->last_list) - pos, \
                             "  %-25s %s\n", #ptok, #runfn); \
            if (n > 0) { \
                pos += n; \
                if (pos >= (int)sizeof(xs->last_list)) \
                    pos = (int)sizeof(xs->last_list) - 1; \
            } \
        } \
    } while(0);
    #include "x_macros.h"
    #undef MODULE_ENTRY

    xs->last_list[sizeof(xs->last_list) - 1] = '\0';
    xs->list_generated = 1;

    printf("[x_macros] Module list:\n%s", xs->last_list);
}

void x_macros_cleanup(void* state) {
    x_macros_init(state);
}

int x_macros_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(XMacrosReportMsg)) {
        return -1;
    }
    XMacrosReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!memchr(state.last_list, '\0', sizeof(state.last_list)) ||
        (payload.list_generated != 0 &&
         payload.list_generated != 1)) {
        return -1;
    }
    if (payload.module_count != (int64_t)state.module_count ||
        payload.declared_count != (int64_t)MOD_COUNT ||
        payload.last_list_len !=
            (int64_t)strlen(state.last_list) ||
        payload.list_generated !=
            (state.list_generated ? 1 : 0)) {
        return -1;
    }
    return 0;
}

XMacrosState* x_macros_module_state(void) {
    return &state;
}

Module* x_macros_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_macros", &state, x_macros_init, x_macros_run, x_macros_cleanup);
    }
    return &m;
}
