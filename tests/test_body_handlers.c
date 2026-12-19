/* Dummy-handler tranche 6: body-cluster handlers (sense, walk,
 * walking, stand, running, vitals). Pins each handler's contract:
 * accepted signal records exactly the producer-reported state;
 * unknown type, malformed/truncated payload, non-finite or
 * out-of-range fields, and inconsistent reports are rejected (-1)
 * with state untouched — fail-closed, never absorbed. No *_run
 * tick fabricates locomotion, stance, or telemetry drift. */

#include "sense.h"
#include "walk.h"
#include "walking.h"
#include "stand.h"
#include "running.h"
#include "vitals.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message binary_msg(MessageType type, const void* payload,
                          size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

int main(void) {
    /* sense: finite reading recorded; NaN/inf/type/size reject. */
    sense_init(sense_module_state());
    SenseReadingMsg reading = {0.42f};
    Message m = binary_msg(MSG_NOTIFY, &reading, sizeof(reading));
    assert(sense_handle_message(&m) == 0);
    assert(sense_module_state()->value == 0.42f);
    m = binary_msg(MSG_REQUEST, &reading, sizeof(reading));
    assert(sense_handle_message(&m) == -1);
    reading.value = NAN;
    m = binary_msg(MSG_NOTIFY, &reading, sizeof(reading));
    assert(sense_handle_message(&m) == -1);
    reading.value = INFINITY;
    m = binary_msg(MSG_NOTIFY, &reading, sizeof(reading));
    assert(sense_handle_message(&m) == -1);
    reading.value = 1.0f;
    m = binary_msg(MSG_NOTIFY, &reading, sizeof(reading) - 1);
    assert(sense_handle_message(&m) == -1);
    assert(sense_module_state()->value == 0.42f);
    assert(sense_handle_message(NULL) == -1);

    /* walk: report recorded exactly; no tick drift; bad fields
     * and stopped-with-speed inconsistency reject untouched. */
    walk_init(walk_module_state());
    WalkReportMsg walk = {1.4f, 90.0f, 12.5f, 80.0f, 1};
    m = binary_msg(MSG_NOTIFY, &walk, sizeof(walk));
    assert(walk_handle_message(&m) == 0);
    assert(walk_module_state()->speed == 1.4f);
    assert(walk_module_state()->direction == 90.0f);
    assert(walk_module_state()->distance_walked == 12.5f);
    assert(walk_module_state()->stamina == 80.0f);
    assert(walk_module_state()->is_walking == 1);
    for (int i = 0; i < 200; i++) walk_run(walk_module_state());
    assert(walk_module_state()->distance_walked == 12.5f);
    assert(walk_module_state()->stamina == 80.0f);
    assert(walk_module_state()->speed == 1.4f);
    m = binary_msg(MSG_BROADCAST, &walk, sizeof(walk));
    assert(walk_handle_message(&m) == -1);
    WalkReportMsg bad_walk = walk;
    bad_walk.direction = 360.0f;
    m = binary_msg(MSG_NOTIFY, &bad_walk, sizeof(bad_walk));
    assert(walk_handle_message(&m) == -1);
    bad_walk = walk; bad_walk.stamina = 100.1f;
    m = binary_msg(MSG_NOTIFY, &bad_walk, sizeof(bad_walk));
    assert(walk_handle_message(&m) == -1);
    bad_walk = walk; bad_walk.speed = NAN;
    m = binary_msg(MSG_NOTIFY, &bad_walk, sizeof(bad_walk));
    assert(walk_handle_message(&m) == -1);
    bad_walk = walk; bad_walk.is_walking = 0; /* speed still 1.4 */
    m = binary_msg(MSG_NOTIFY, &bad_walk, sizeof(bad_walk));
    assert(walk_handle_message(&m) == -1);
    bad_walk = walk; bad_walk.is_walking = 2;
    m = binary_msg(MSG_NOTIFY, &bad_walk, sizeof(bad_walk));
    assert(walk_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &walk, sizeof(walk) - 1);
    assert(walk_handle_message(&m) == -1);
    assert(walk_module_state()->distance_walked == 12.5f);
    assert(walk_module_state()->is_walking == 1);

    /* walking: report recorded; step counts only; no tick drift;
     * bad terrain/balance reject untouched. */
    walking_init(walking_module_state());
    WalkingReportMsg gait = {40, 90.0f, 0.9f, 0.25f, TERRAIN_UPHILL};
    m = binary_msg(MSG_NOTIFY, &gait, sizeof(gait));
    assert(walking_handle_message(&m) == 0);
    assert(walking_module_state()->step_count == 40);
    assert(walking_module_state()->cadence == 90.0f);
    assert(walking_module_state()->balance == 0.9f);
    assert(walking_module_state()->terrain_type == TERRAIN_UPHILL);
    walking_step(walking_module_state());
    assert(walking_module_state()->step_count == 41);
    assert(walking_module_state()->cadence == 90.0f);
    assert(walking_module_state()->balance == 0.9f);
    assert(walking_module_state()->gait_phase == 0.25f);
    for (int i = 0; i < 200; i++) walking_run(walking_module_state());
    assert(walking_module_state()->gait_phase == 0.25f);
    assert(walking_module_state()->balance == 0.9f);
    assert(walking_module_state()->cadence == 90.0f);
    WalkingReportMsg bad_gait = gait;
    bad_gait.terrain_type = TERRAIN_STAIRS + 1;
    m = binary_msg(MSG_NOTIFY, &bad_gait, sizeof(bad_gait));
    assert(walking_handle_message(&m) == -1);
    bad_gait = gait; bad_gait.balance = 1.1f;
    m = binary_msg(MSG_NOTIFY, &bad_gait, sizeof(bad_gait));
    assert(walking_handle_message(&m) == -1);
    bad_gait = gait; bad_gait.step_count = -1;
    m = binary_msg(MSG_NOTIFY, &bad_gait, sizeof(bad_gait));
    assert(walking_handle_message(&m) == -1);
    bad_gait = gait; bad_gait.cadence = INFINITY;
    m = binary_msg(MSG_NOTIFY, &bad_gait, sizeof(bad_gait));
    assert(walking_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &gait, sizeof(gait));
    assert(walking_handle_message(&m) == -1);
    assert(walking_module_state()->step_count == 41);

    /* stand: report recorded; maintain restarts interval only,
     * shift invents nothing; no tick drift; bad fields reject. */
    stand_init(stand_module_state());
    StandReportMsg stance = {0.8f, 0.7f, 3.5f, 45.0f};
    m = binary_msg(MSG_NOTIFY, &stance, sizeof(stance));
    assert(stand_handle_message(&m) == 0);
    assert(stand_module_state()->stability == 0.8f);
    assert(stand_module_state()->posture_quality == 0.7f);
    for (int i = 0; i < 200; i++) stand_run(stand_module_state());
    assert(stand_module_state()->stand_duration == 45.0f);
    assert(stand_module_state()->energy_cost == 3.5f);
    assert(stand_module_state()->stability == 0.8f);
    stand_maintain(stand_module_state());
    assert(stand_module_state()->stand_duration == 0.0f);
    assert(stand_module_state()->stability == 0.8f);
    assert(stand_module_state()->posture_quality == 0.7f);
    stand_shift_weight(stand_module_state());
    assert(stand_module_state()->stability == 0.8f);
    assert(stand_module_state()->posture_quality == 0.7f);
    StandReportMsg bad_stance = stance;
    bad_stance.stability = -0.1f;
    m = binary_msg(MSG_NOTIFY, &bad_stance, sizeof(bad_stance));
    assert(stand_handle_message(&m) == -1);
    bad_stance = stance; bad_stance.energy_cost = NAN;
    m = binary_msg(MSG_NOTIFY, &bad_stance, sizeof(bad_stance));
    assert(stand_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &stance, sizeof(stance) - 1);
    assert(stand_handle_message(&m) == -1);
    assert(stand_module_state()->stability == 0.8f);

    /* running: report recorded; start invents no metrics; no tick
     * drift; stopped-with-speed inconsistency rejects. */
    running_init(running_module_state());
    running_start(running_module_state());
    assert(running_module_state()->is_running == 1);
    assert(running_module_state()->speed == 0.0f);
    assert(running_module_state()->heart_rate_elevation == 0.0f);
    RunningReportMsg run = {3.2f, 0.64f, 35.0f, 1.1f, 75.0f, 1};
    m = binary_msg(MSG_NOTIFY, &run, sizeof(run));
    assert(running_handle_message(&m) == 0);
    assert(running_module_state()->speed == 3.2f);
    assert(running_module_state()->endurance == 75.0f);
    for (int i = 0; i < 200; i++) running_run(running_module_state());
    assert(running_module_state()->endurance == 75.0f);
    assert(running_module_state()->heart_rate_elevation == 35.0f);
    assert(running_module_state()->is_running == 1);
    RunningReportMsg bad_run = run;
    bad_run.is_running = 0; /* speed/pace still nonzero */
    m = binary_msg(MSG_NOTIFY, &bad_run, sizeof(bad_run));
    assert(running_handle_message(&m) == -1);
    bad_run = run; bad_run.endurance = 101.0f;
    m = binary_msg(MSG_NOTIFY, &bad_run, sizeof(bad_run));
    assert(running_handle_message(&m) == -1);
    bad_run = run; bad_run.stride_length = -1.0f;
    m = binary_msg(MSG_NOTIFY, &bad_run, sizeof(bad_run));
    assert(running_handle_message(&m) == -1);
    m = binary_msg(MSG_TIMER, &run, sizeof(run));
    assert(running_handle_message(&m) == -1);
    assert(running_module_state()->speed == 3.2f);

    /* vitals: NAN sentinel until a producer report; report
     * recorded, counts untouched; no tick synthesis; bad fields
     * reject with prior measurements untouched. */
    vitals_init(vitals_module_state());
    assert(isnan(vitals_get_health_score(vitals_module_state())));
    for (int i = 0; i < 200; i++) vitals_run(vitals_module_state());
    assert(isnan(vitals_module_state()->cpu_load));
    VitalsReportMsg vitals = {0.2f, 0.4f, 0.6f, 12.5f};
    m = binary_msg(MSG_NOTIFY, &vitals, sizeof(vitals));
    assert(vitals_handle_message(&m) == 0);
    assert(vitals_module_state()->cpu_load == 0.2f);
    assert(vitals_module_state()->uptime_hours == 12.5f);
    assert(vitals_module_state()->initialized == 1);
    assert(vitals_module_state()->tick_count == 0);
    assert(vitals_module_state()->error_count == 0);
    assert(vitals_module_state()->recovery_count == 0);
    assert(fabsf(vitals_get_health_score(vitals_module_state()) -
                 0.6f) < 0.0001f);
    VitalsReportMsg bad_vitals = vitals;
    bad_vitals.cpu_load = NAN;
    m = binary_msg(MSG_NOTIFY, &bad_vitals, sizeof(bad_vitals));
    assert(vitals_handle_message(&m) == -1);
    bad_vitals = vitals; bad_vitals.temperature = 1.5f;
    m = binary_msg(MSG_NOTIFY, &bad_vitals, sizeof(bad_vitals));
    assert(vitals_handle_message(&m) == -1);
    bad_vitals = vitals; bad_vitals.uptime_hours = -1.0f;
    m = binary_msg(MSG_NOTIFY, &bad_vitals, sizeof(bad_vitals));
    assert(vitals_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &vitals, sizeof(vitals));
    assert(vitals_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &vitals, sizeof(vitals) - 1);
    assert(vitals_handle_message(&m) == -1);
    assert(vitals_module_state()->cpu_load == 0.2f);

    printf("test_body_handlers: all assertions passed\n");
    return 0;
}
