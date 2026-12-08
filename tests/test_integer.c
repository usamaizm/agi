#include "integer.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    IntegerState state;
    integer_init(&state);

    assert(state.value == 0);
    assert(state.min == INT64_MIN);
    assert(state.max == INT64_MAX);

    integer_set(&state, INT64_MAX);
    integer_add(&state, 1);
    assert(state.value == INT64_MAX);
    assert(state.overflow_count == 1);

    integer_set(&state, INT64_MIN);
    integer_add(&state, -1);
    assert(state.value == INT64_MIN);
    assert(state.overflow_count == 2);

    integer_set(&state, INT64_MAX);
    integer_multiply(&state, 2);
    assert(state.value == INT64_MAX);
    assert(state.overflow_count == 3);

    integer_set(&state, INT64_MIN);
    integer_multiply(&state, -1);
    assert(state.value == INT64_MAX);
    assert(state.overflow_count == 4);

    integer_set(&state, INT64_MAX);
    integer_multiply(&state, -2);
    assert(state.value == INT64_MIN);
    assert(state.overflow_count == 5);

    integer_set(&state, -3);
    integer_multiply(&state, -4);
    assert(state.value == 12);

    integer_set(&state, 3);
    integer_multiply(&state, -4);
    assert(state.value == -12);

    integer_set(&state, 42);
    integer_multiply(&state, 0);
    assert(state.value == 0);

    puts("portable 64-bit integer boundaries passed");
    return 0;
}
