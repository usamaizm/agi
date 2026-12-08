#include "weak.h"
#include <string.h>
#include "context.h"

#ifdef __GNUC__

int WEAK weak_default_handler(const char* msg) {
    (void)msg;
    return -1;
}



void weak_install(WeakState* ws, const char* symbol) {
    if (!ws) return;
    ws->override_count++;
    strncpy(ws->last_symbol, symbol, sizeof(ws->last_symbol) - 1);
    ws->last_symbol[sizeof(ws->last_symbol) - 1] = '\0';
}

int weak_call_default(WeakState* ws, const char* msg) {
    if (ws) ws->default_count++;
    int ret = weak_default_handler(msg);
    if (ret == -1 && ws) {
        ws->override_count++;
    }
    return ret;
}

int weak_get_count(WeakState* ws) {
    return ws ? ws->default_count : 0;
}

#endif

void weak_init(void* state) {
    (void)state;
}

void weak_run(void* state) {
    WeakState* ws = (WeakState*)state;
    if (!ws) return;
    if (ws->override_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void weak_cleanup(void* state) {
    (void)state;
}

static WeakState weak_state = {0};

WeakState* weak_module_state(void) {
    return &weak_state;
}

Module* weak_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "weak", &weak_state, weak_init, weak_run, weak_cleanup);
    }
    return &m;
}
