#include "module.h"
#include "module_registry.h"
#include <stdio.h>

typedef struct {
    int module_count;
    int list_generated;
    char last_list[1024];
} XMacrosState;

void x_macros_init(void* state) {
    XMacrosState* xs = (XMacrosState*)state;
    xs->module_count = MOD_COUNT;
    xs->list_generated = 0;
    xs->last_list[0] = '\0';
}

void x_macros_run(void* state) {
    XMacrosState* xs = (XMacrosState*)state;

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
    (void)state;
}

static XMacrosState state = {0};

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
