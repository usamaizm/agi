#include "drive.h"

#include <assert.h>
#include <math.h>
#include <string.h>

int main(void) {
    DriveState state;
    memset(&state, 0xA5, sizeof(state));
    drive_init(&state);

    assert(state.drive_count == 8);
    int active_count = 0;
    for (int i = 0; i < MAX_DRIVES; ++i) {
        if (state.drives[i].active) active_count++;
    }
    assert(active_count == state.drive_count);
    assert(!state.drives[APPETITE_HUNGER].active);
    assert(!state.drives[APPETITE_THIRST].active);
    assert(!state.drives[APPETITE_SLEEP].active);

    float autonomy_before = state.drives[APPETITE_AUTONOMY].current;
    float exploration_before = state.drives[APPETITE_EXPLORATION].current;
    drive_run(&state);
    assert(state.drives[APPETITE_AUTONOMY].current < autonomy_before);
    assert(state.drives[APPETITE_EXPLORATION].current < exploration_before);
    assert(state.total_urgency >= 0.0f && state.total_urgency < 0.01f);

    drive_update(&state, APPETITE_AUTONOMY, 0.0f);
    assert(state.drives[APPETITE_AUTONOMY].current == 0.0f);
    assert(drive_get_strongest(&state) == APPETITE_AUTONOMY);
    drive_update(&state, APPETITE_AUTONOMY, 0.25f);
    assert(fabsf(state.drives[APPETITE_AUTONOMY].current - 0.25f) < 0.0001f);

    drive_update(&state, APPETITE_HUNGER, 0.1f);
    assert(!state.drives[APPETITE_HUNGER].active);
    assert(state.drive_count == 8);

    drive_init(NULL);
    drive_run(NULL);
    drive_update(NULL, APPETITE_CURIOSITY, 0.0f);
    assert(drive_get_urgency(NULL) == 0.0f);
    return 0;
}
