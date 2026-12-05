#include "path_hint.h"
#include <stdio.h>
#include <string.h>

int path_hot_compute(int x) {
    return x * x + 2 * x + 1;
}

int path_cold_error(const char* msg) {
    fprintf(stderr, "[path_hint] COLD error path: %s\n", msg);
    return -1;
}

int path_inline_add(int a, int b) {
    return a + b;
}

int path_noinline_slow(int x) {
    int sum = 0;
    for (int i = 0; i < x; i++) sum += i;
    return sum;
}

void path_hint_init(void* state) {
    PathHintState* ps = (PathHintState*)state;
    ps->hot_calls = 0;
    ps->cold_calls = 0;
    ps->inline_calls = 0;
    ps->noinline_calls = 0;
    ps->last_value = 0;
}

void path_hint_run(void* state) {
    PathHintState* ps = (PathHintState*)state;

    ps->hot_calls++;
    int hot = path_hot_compute(5);

    ps->inline_calls++;
    int add = path_inline_add(10, 20);

    ps->noinline_calls++;
    int slow = path_noinline_slow(100);

    ps->last_value = hot + add + slow;

    printf("[path_hint] hot=%d inline=%d noinline=%d sum=%d\n",
           hot, add, slow, ps->last_value);
    printf("[path_hint] calls: hot=%d inline=%d noinline=%d\n",
           ps->hot_calls, ps->inline_calls, ps->noinline_calls);

    ps->cold_calls++;
    path_cold_error("demonstration path (not an actual error)");
}

void path_hint_cleanup(void* state) {
    (void)state;
}

static PathHintState state = {0};

PathHintState* path_hint_module_state(void) {
    return &state;
}

Module* path_hint_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "path_hint", &state,
                      path_hint_init, path_hint_run, path_hint_cleanup);
    }
    return &m;
}
