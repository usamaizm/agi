/* test_sensor_grounding — lane AW: sensor grounding into the
 * world model, PROPOSED only. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sensor_grounding.h"

static int failures = 0;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
                   failures++; } \
} while (0)

static Observation make_obs(const char* source, uint32_t seq,
                            int64_t measured_ms, float value,
                            float precision) {
    Observation obs;
    memset(&obs, 0, sizeof(obs));
    obs.magic = OBSERVATION_MAGIC;
    obs.seq = seq;
    obs.measured_ms = measured_ms;
    memcpy(obs.source, source, strlen(source) + 1);
    obs.sensor_id = 4;
    obs.modality = OBS_SENSOR;
    obs.value = value;
    obs.precision = precision;
    return obs;
}

int main(void) {
    static KnowledgeBase kb;
    kb_init(&kb);
    SensorGroundingBinding binding = {
        "port_queue_depth", "message_bus", "queue_depth", "messages"};
    SensorGroundingState state;
    sensor_grounding_state_init(&state);
    uint32_t id = 0;

    /* A fresh reading grounds as one PROPOSED fact, basis NONE,
     * confidence exactly the declared precision, validity instant
     * exactly the measurement time. */
    Observation obs = make_obs("port_queue_depth", 1, 1000, 3.0f, 0.9f);
    CHECK(sensor_grounding_ground(&kb, &state, &binding, &obs, &id) ==
          SENSOR_GROUNDING_OK);
    CHECK(id == 1 && kb.fact_count == 1);
    const KbFact* f = kb_world_fact(&kb, id);
    CHECK(f && f->status == KB_FACT_PROPOSED);
    CHECK(f && f->basis == KB_BASIS_NONE);
    CHECK(f && strcmp(f->subject, "message_bus") == 0);
    CHECK(f && strcmp(f->predicate, "queue_depth") == 0);
    CHECK(f && strcmp(f->object, "3 messages") == 0);
    CHECK(f && strcmp(f->source, "sensor:port_queue_depth") == 0);
    CHECK(f && fabs(f->confidence - 0.9) < 1e-6);
    CHECK(f && f->valid_from == 1000 && f->valid_until == 1000);
    CHECK(kb_world_count_status(&kb, KB_FACT_ACCEPTED) == 0);
    CHECK(state.counters.grounded == 1);

    /* Same reading again: duplicate, existing id, no second fact. */
    uint32_t dup_id = 0;
    CHECK(sensor_grounding_ground(&kb, &state, &binding, &obs,
                                  &dup_id) == SENSOR_GROUNDING_DUPLICATE);
    CHECK(dup_id == id && kb.fact_count == 1);
    CHECK(state.counters.duplicates == 1);

    /* Newer reading, new value: a second PROPOSED fact; the first
     * is history at its own instant, not overwritten. */
    obs = make_obs("port_queue_depth", 2, 2000, 5.0f, 1.0f);
    CHECK(sensor_grounding_ground(&kb, &state, &binding, &obs, &id) ==
          SENSOR_GROUNDING_OK);
    CHECK(kb.fact_count == 2);
    CHECK(kb_world_count_status(&kb, KB_FACT_PROPOSED) == 2);

    /* Older instant than the newest grounded: stale, counted,
     * store untouched. */
    obs = make_obs("port_queue_depth", 3, 1500, 4.0f, 1.0f);
    CHECK(sensor_grounding_ground(&kb, &state, &binding, &obs, NULL) ==
          SENSOR_GROUNDING_ERR_STALE);
    CHECK(kb.fact_count == 2 && state.counters.rejected_stale == 1);

    /* Same instant, different value: conflict, counted. */
    obs = make_obs("port_queue_depth", 4, 2000, 6.0f, 1.0f);
    CHECK(sensor_grounding_ground(&kb, &state, &binding, &obs, NULL) ==
          SENSOR_GROUNDING_ERR_CONFLICT);
    CHECK(kb.fact_count == 2 && state.counters.rejected_conflict == 1);

    /* Replayed sequence number: stale even with a newer clock. */
    obs = make_obs("port_queue_depth", 2, 3000, 7.0f, 1.0f);
    CHECK(sensor_grounding_ground(&kb, &state, &binding, &obs, NULL) ==
          SENSOR_GROUNDING_ERR_STALE);
    CHECK(kb.fact_count == 2 && state.counters.rejected_stale == 2);

    /* Invalid readings reject fail-closed and counted: non-finite
     * value, precision outside 0..1, unmeasured time, wrong
     * sensor for the binding, bad magic, text modality. */
    struct { Observation o; } bad[6];
    bad[0].o = make_obs("port_queue_depth", 5, 3000, NAN, 1.0f);
    bad[1].o = make_obs("port_queue_depth", 5, 3000, 1.0f, 1.5f);
    bad[2].o = make_obs("port_queue_depth", 5, 0, 1.0f, 1.0f);
    bad[3].o = make_obs("gyro", 5, 3000, 1.0f, 1.0f);
    bad[4].o = make_obs("port_queue_depth", 5, 3000, 1.0f, 1.0f);
    bad[4].o.magic = 0;
    bad[5].o = make_obs("port_queue_depth", 5, 3000, 1.0f, 1.0f);
    bad[5].o.modality = OBS_TEXT;
    for (int i = 0; i < 6; i++)
        CHECK(sensor_grounding_ground(&kb, &state, &binding, &bad[i].o,
                                      NULL) ==
              SENSOR_GROUNDING_ERR_INVALID);
    CHECK(kb.fact_count == 2 && state.counters.rejected_invalid == 6);
    CHECK(kb_world_count_status(&kb, KB_FACT_ACCEPTED) == 0);

    /* Precision 0 = unmeasured: grounds with confidence 0, never
     * dressed up as certainty. -0.0 renders as 0. */
    SensorGroundingBinding rss = {
        "process_rss_kb", "process", "resident_set_size", "os_units"};
    SensorGroundingState rss_state;
    sensor_grounding_state_init(&rss_state);
    obs = make_obs("process_rss_kb", 0, 3000, -0.0f, 0.0f);
    CHECK(sensor_grounding_ground(&kb, &rss_state, &rss, &obs, &id) ==
          SENSOR_GROUNDING_OK);
    f = kb_world_fact(&kb, id);
    CHECK(f && f->confidence == 0.0);
    CHECK(f && strcmp(f->object, "0 os_units") == 0);
    CHECK(f && f->status == KB_FACT_PROPOSED);

    /* A state bound to one sensor refuses another binding. */
    CHECK(sensor_grounding_ground(&kb, &rss_state, &binding, &obs,
                                  NULL) == SENSOR_GROUNDING_ERR_INVALID);

    /* Null inputs reject without crashing or counting a ground. */
    CHECK(sensor_grounding_ground(NULL, &state, &binding, &obs, NULL) ==
          SENSOR_GROUNDING_ERR_INVALID);
    CHECK(sensor_grounding_ground(&kb, &state, NULL, &obs, NULL) ==
          SENSOR_GROUNDING_ERR_INVALID);
    CHECK(sensor_grounding_ground(&kb, &state, &binding, NULL, NULL) ==
          SENSOR_GROUNDING_ERR_INVALID);

    if (failures) {
        printf("test_sensor_grounding: %d failure(s)\n", failures);
        return 1;
    }
    printf("test_sensor_grounding: OK\n");
    return 0;
}
