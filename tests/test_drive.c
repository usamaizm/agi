#include "drive.h"

#include <assert.h>
#include <math.h>
#include <string.h>

int main(void) {
    DriveState state;
    memset(&state, 0xA5, sizeof(state));
    drive_init(&state);

    /* Declared appetites only: named, none active, values
     * unreported instead of invented. */
    assert(state.drive_count == 0);
    assert(state.total_urgency == 0.0f);
    for (int i = 0; i < MAX_DRIVES; ++i) {
        assert(!state.drives[i].active);
        assert(state.drives[i].type == (AppType)i);
        assert(state.drives[i].name[0] != '\0');
        assert(state.drives[i].current == -1.0f);
        assert(state.drives[i].target == -1.0f);
        assert(state.drives[i].threshold == -1.0f);
        assert(state.drives[i].decay == -1.0f);
    }
    assert(drive_get_strongest(&state) == (AppType)-1);

    /* Ticking decays and satisfies nothing. */
    drive_run(&state);
    assert(state.drive_count == 0);
    assert(state.total_urgency == 0.0f);

    /* An inactive slot records no update. */
    drive_update(&state, APPETITE_AUTONOMY, 0.0f);
    assert(!state.drives[APPETITE_AUTONOMY].active);
    assert(state.drives[APPETITE_AUTONOMY].current == -1.0f);

    /* A producer-reported active slot: urgency is exact and
     * updates record exactly. */
    AppDrive* autonomy = &state.drives[APPETITE_AUTONOMY];
    autonomy->current = 0.1f;
    autonomy->target = 0.4f;
    autonomy->threshold = 0.3f;
    autonomy->decay = 0.99f;
    autonomy->active = 1;
    drive_run(&state);
    assert(state.drive_count == 1);
    assert(fabsf(state.total_urgency - 0.2f) < 0.0001f);
    assert(drive_get_strongest(&state) == APPETITE_AUTONOMY);
    drive_update(&state, APPETITE_AUTONOMY, 0.25f);
    assert(fabsf(state.drives[APPETITE_AUTONOMY].current - 0.25f) < 0.0001f);
    assert(fabsf(state.total_urgency - 0.05f) < 0.0001f);
    drive_update(&state, APPETITE_AUTONOMY, 2.0f);
    assert(fabsf(state.drives[APPETITE_AUTONOMY].current - 0.25f) < 0.0001f);

    drive_init(NULL);
    drive_run(NULL);
    drive_update(NULL, APPETITE_CURIOSITY, 0.0f);
    assert(drive_get_urgency(NULL) == -1.0f);
    assert(drive_get_strongest(NULL) == (AppType)-1);
    return 0;
}
