#include "must_check.h"
#include <stdio.h>
#include <string.h>

int must_check_compute(int a, int b) {
    return a * b + a + b;
}

int must_check_validate(const char* input) {
    if (!input || input[0] == '\0') return -1;
    return (int)strlen(input);
}

int must_check_allocate(int size) {
    (void)size;
    return size > 0 ? size : -1;
}

void must_check_init(void* state) {
    MustCheckState* ms = (MustCheckState*)state;
    ms->calls_made = 0;
    ms->results_used = 0;
    ms->results_ignored = 0;
    ms->last_result = 0;
}

void must_check_run(void* state) {
    MustCheckState* ms = (MustCheckState*)state;

    int r1 = must_check_compute(3, 4);
    ms->results_used++;
    ms->last_result = r1;

    int r2 = must_check_validate("hello");
    ms->results_used++;
    ms->last_result += r2;

    ms->calls_made = 2;
    ms->results_ignored = ms->calls_made - ms->results_used;

    printf("[must_check] compute(3,4)=%d validate(\"hello\")=%d sum=%d\n",
           r1, r2, ms->last_result);
    printf("[must_check] %d calls, %d used, %d ignored (by design in demo)\n",
           ms->calls_made, ms->results_used, ms->results_ignored);
}

void must_check_cleanup(void* state) {
    (void)state;
}

int must_check_used_count(MustCheckState* ms) {
    return ms ? ms->results_used : 0;
}

int must_check_ignored_count(MustCheckState* ms) {
    return ms ? ms->results_ignored : 0;
}

static MustCheckState state = {0};

MustCheckState* must_check_module_state(void) {
    return &state;
}

Module* must_check_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "must_check", &state,
                      must_check_init, must_check_run, must_check_cleanup);
    }
    return &m;
}
