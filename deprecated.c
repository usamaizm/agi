#include "deprecated.h"
#include <stdio.h>
#include <string.h>

int deprecated_old_approach(int x) {
    return x * 2;
}

int deprecated_new_approach(int x) {
    return x * 2 + 1;
}

void deprecated_init(void* state) {
    DeprecatedState* ds = (DeprecatedState*)state;
    ds->old_call_count = 0;
    ds->new_call_count = 0;
    ds->warning_count = 0;
    ds->last_function[0] = '\0';
}

void deprecated_run(void* state) {
    DeprecatedState* ds = (DeprecatedState*)state;

    int r1 = deprecated_new_approach(5);
    ds->new_call_count++;
    strncpy(ds->last_function, "new_approach", sizeof(ds->last_function) - 1);
    ds->last_function[sizeof(ds->last_function) - 1] = '\0';

    printf("[deprecated] new_approach(5) = %d\n", r1);
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
    printf("[deprecated] DEPRECATED_ENUM value = %d\n", LEGACY_WAY);
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
}

void deprecated_cleanup(void* state) {
    (void)state;
}

int deprecated_count(DeprecatedState* ds) {
    return ds ? ds->old_call_count + ds->new_call_count : 0;
}

static DeprecatedState state = {0};

DeprecatedState* deprecated_module_state(void) {
    return &state;
}

Module* deprecated_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "deprecated", &state,
                      deprecated_init, deprecated_run, deprecated_cleanup);
    }
    return &m;
}
