/*
 * Regression tests for the values module's portable, named union views.
 */

#include "values.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    ValuesState state = {0};

    values_init(&state);
    assert(state.value.ab.a == 0);
    assert(state.value.ab.b == 0);
    assert(state.last_access == -1);

    assert(values_set_ab(&state, 10, 20) == 0);
    assert(state.value.ab.a == 10);
    assert(state.value.ab.b == 20);
    assert(values_get_raw(&state, 0) == 10);
    assert(values_get_raw(&state, 1) == 20);
    assert(state.last_access == 0);

    assert(values_set_xy(&state, 99, 88) == 0);
    assert(state.value.xy.x == 99);
    assert(state.value.xy.y == 88);
    assert(values_get_raw(&state, 0) == 99);
    assert(values_get_raw(&state, 1) == 88);
    assert(state.last_access == 1);

    assert(values_set_ab(NULL, 1, 2) == -1);
    assert(values_set_xy(NULL, 1, 2) == -1);
    assert(values_get_raw(NULL, 0) == -1);
    assert(values_get_raw(&state, -1) == -1);
    assert(values_get_raw(&state, 2) == -1);

    values_init(NULL);
    values_run(NULL);
    values_cleanup(NULL);

    puts("values tests passed");
    return 0;
}
