#include "attention.h"

#include <assert.h>
#include <math.h>
#include <string.h>

int main(void) {
    AttentionState state;
    attention_init(NULL);
    attention_init(&state);

    assert(attention_focus(NULL, "x", 0.5f) == -1);
    assert(attention_focus(&state, NULL, 0.5f) == -1);
    assert(attention_focus(&state, "", 0.5f) == -1);
    assert(attention_focus(&state, "nan", NAN) == -1);

    int first = attention_focus(&state, "goal:learn", 0.9f);
    assert(first == 0);
    assert(state.current_focus == first);

    int second = attention_focus(&state, "urgent:contradiction", 0.3f);
    assert(second == 1);
    attention_bottom_up(&state, "urgent:contradiction", 1.0f, 1.0f);
    assert(state.items[second].salience > state.items[first].salience);
    assert(state.current_focus == second);

    /* Selection is repeatable and does not depend on global rand() state. */
    int selected = attention_select_next(&state);
    assert(selected == second);
    int shifts = state.total_shifts;
    for (int i = 0; i < 20; ++i) attention_run(&state);
    assert(state.current_focus == second);
    assert(state.total_shifts == shifts);

    attention_top_down(&state, "goal", 0.7f);
    assert(state.items[first].relevance <= 1.0f);
    attention_bottom_up(&state, "bad", NAN, 0.2f);
    assert(state.item_count == 2);

    const char* spotlight[MAX_ATTENTION_ITEMS];
    assert(attention_get_spotlight(&state, spotlight, MAX_ATTENTION_ITEMS) >= 1);
    assert(attention_get_current(&state) >= 0.2f);
    return 0;
}
