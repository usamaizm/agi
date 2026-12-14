#include "cognition_persistence.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Milestone D (D1): the v1-acceptance check below rebuilds a v1
 * file surgically from a v2 file, so it needs the snapshot header
 * layout (20 bytes: magic 8, version u32 LE, length u32 LE,
 * checksum u32 LE) and the FNV-1a checksum. The prediction
 * counters sit at payload offsets 23596 (scored) and 23600
 * (correct), right after prediction_accuracy; a v1 payload is
 * the v2 payload with those 8 bytes removed (23,692 bytes). */
#define COG_TEST_HEADER_LEN 20
#define COG_TEST_V4_PAYLOAD_LEN 27252
#define COG_TEST_V3_PAYLOAD_LEN 23908
#define COG_TEST_V2_PAYLOAD_LEN 23700
#define COG_TEST_V1_PAYLOAD_LEN 23692
#define COG_TEST_COUNTER_OFF 23596

static uint32_t test_get_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void test_put_u32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
    p[2] = (unsigned char)((v >> 16) & 0xffu);
    p[3] = (unsigned char)((v >> 24) & 0xffu);
}

static uint32_t test_fnv1a(const unsigned char *data, size_t len)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; i++) {
        h ^= data[i];
        h *= 16777619u;
    }
    return h;
}

int main(void) {
    Cognition source, restored, before;
    memset(&source, 0, sizeof source);
    source.curiosity_level = 0.73f;
    source.learning_rate = 0.12f;
    source.prediction_accuracy = 0.91f;
    source.appreciation = 0.82f;
    source.cycles = 42;
    /* Milestone D (D1): the prediction counters (the Milestone B
     * gap — they reset on load before D1) round-trip in v2. */
    source.predictions_scored = 7;
    source.predictions_correct = 5;
    source.concept_count = 1;
    strcpy(source.concepts[0].name, "gravity");
    source.concepts[0].type = PERCEPT_OBJECT;
    source.concepts[0].activation = 0.875f;
    source.concepts[0].last_observed = 37;
    source.relation_count = 1;
    strcpy(source.relations[0].from, "mass");
    strcpy(source.relations[0].to, "gravity");
    strcpy(source.relations[0].type, "causal");
    source.relations[0].strength = 0.66f;
    source.relations[0].observed = 4;
    source.hypo_count = 1;
    strcpy(source.hypotheses[0].hypothesis, "mass causes gravity");
    source.hypotheses[0].confidence = 0.8f;
    source.goal_count = 1;
    strcpy(source.goals[0].goal_text, "learn physics");
    source.goals[0].priority = 0.9f;
    source.goals[0].active = 1;
    source.goals[0].status = 1;
    source.plan_count = 1;
    source.plans[0].step_count = 1;
    strcpy(source.plans[0].steps[0].step_text, "observe");
    source.plans[0].steps[0].value = 0.5f;
    source.plans[0].current_step = 1;
    source.plans[0].status = 1;
    source.agency_enabled = 1;
    source.agency_paused = 0;
    source.agency_budget = 5;
    source.agency_actions = 3;
    source.agency_decision_count = 1;
    source.agency_decision_next = 1;
    source.agency_decision_sequence = 1;
    source.agency_decisions[0].kind = COG_AGENCY_DECISION_ACT;
    source.agency_decisions[0].reason = COG_AGENCY_REASON_GOAL_STEP;
    source.agency_decisions[0].outcome = COG_AGENCY_OUTCOME_SUCCEEDED;
    source.agency_decisions[0].goal_index = 0;
    source.agency_decisions[0].step_index = 1;
    source.agency_decisions[0].budget_before = 5;
    source.agency_decisions[0].budget_after = 4;
    source.agency_decisions[0].sequence = 1;
    source.agency_decisions[0].cycle = 12;
    source.agency_decisions[0].goal_priority = 0.75f;
    strcpy(source.agency_decisions[0].action, "Evaluate evidence");
    strcpy(source.agency_decisions[0].rationale, "Graph relation verified.");
    source.behavior_count = 1;
    strcpy(source.behaviors[0].action, "explore");
    source.behaviors[0].utility = 0.7f;
    source.profile_total_us = 123456;

    assert(cognition_save(&source, "test-cognition.dat") == 0);
    memset(&restored, 0xA5, sizeof restored);
    assert(cognition_load(&restored, "test-cognition.dat") == 0);
    assert(restored.concept_count == 1);
    assert(strcmp(restored.concepts[0].name, "gravity") == 0);
    assert(restored.concepts[0].last_observed == 37);
    assert(restored.relation_count == 1);
    assert(strcmp(restored.relations[0].type, "causal") == 0);
    assert(restored.hypo_count == 1);
    assert(strcmp(restored.hypotheses[0].hypothesis, "mass causes gravity") == 0);
    assert(restored.goal_count == 1 && restored.goals[0].active == 1);
    assert(restored.goals[0].status == 1);
    assert(restored.plan_count == 1 && restored.plans[0].step_count == 1);
    assert(restored.plans[0].current_step == 1 && restored.plans[0].status == 1);
    assert(restored.agency_enabled == 1 && restored.agency_paused == 0 && restored.agency_budget == 5 && restored.agency_actions == 3);
    assert(restored.agency_decision_count == 1 && restored.agency_decision_next == 1);
    assert(restored.agency_decision_sequence == 1);
    assert(restored.agency_decisions[0].kind == COG_AGENCY_DECISION_ACT);
    assert(restored.agency_decisions[0].outcome == COG_AGENCY_OUTCOME_SUCCEEDED);
    assert(strcmp(restored.agency_decisions[0].action, "Evaluate evidence") == 0);
    assert(strcmp(restored.plans[0].steps[0].step_text, "observe") == 0);
    assert(restored.behavior_count == 1);
    assert(restored.cycles == 42);
    assert(restored.profile_total_us == 123456);
    assert(restored.curiosity_level > 0.72f && restored.curiosity_level < 0.74f);
    /* Milestone D (D1): the counters survive the round-trip. */
    assert(restored.predictions_scored == 7);
    assert(restored.predictions_correct == 5);

    /* v4 appends the decision ledger. Rebuild v3/v2/v1 payloads from
     * stable prefixes to verify all prior snapshot formats still load. */
    {
        unsigned char v4[COG_TEST_HEADER_LEN + COG_TEST_V4_PAYLOAD_LEN];
        FILE *rf = fopen("test-cognition.dat", "rb");
        assert(rf != NULL);
        assert(fread(v4, 1, sizeof v4, rf) == sizeof v4);
        assert(fclose(rf) == 0);
        assert(memcmp(v4, "AGICOGN1", 8) == 0);
        assert(test_get_u32(v4 + 8) == 4);
        assert(test_get_u32(v4 + 12) == COG_TEST_V4_PAYLOAD_LEN);

        unsigned char v3[COG_TEST_HEADER_LEN + COG_TEST_V3_PAYLOAD_LEN];
        memcpy(v3, v4, COG_TEST_HEADER_LEN);
        test_put_u32(v3 + 8, 3);
        test_put_u32(v3 + 12, COG_TEST_V3_PAYLOAD_LEN);
        memcpy(v3 + COG_TEST_HEADER_LEN, v4 + COG_TEST_HEADER_LEN, COG_TEST_V3_PAYLOAD_LEN);
        test_put_u32(v3 + 16, test_fnv1a(v3 + COG_TEST_HEADER_LEN, COG_TEST_V3_PAYLOAD_LEN));
        FILE *v3f = fopen("test-cognition-v3.dat", "wb");
        assert(v3f != NULL);
        assert(fwrite(v3, 1, sizeof v3, v3f) == sizeof v3);
        assert(fclose(v3f) == 0);
        memset(&restored, 0xA5, sizeof restored);
        assert(cognition_load(&restored, "test-cognition-v3.dat") == 0);
        assert(restored.agency_enabled == 1 && restored.agency_budget == 5);
        assert(restored.agency_decision_count == 0 && restored.agency_decision_sequence == 0);

        unsigned char v2[COG_TEST_HEADER_LEN + COG_TEST_V2_PAYLOAD_LEN];
        memcpy(v2, v3, COG_TEST_HEADER_LEN);
        test_put_u32(v2 + 8, 2);
        test_put_u32(v2 + 12, COG_TEST_V2_PAYLOAD_LEN);
        memcpy(v2 + COG_TEST_HEADER_LEN, v3 + COG_TEST_HEADER_LEN, COG_TEST_V2_PAYLOAD_LEN);
        test_put_u32(v2 + 16, test_fnv1a(v2 + COG_TEST_HEADER_LEN, COG_TEST_V2_PAYLOAD_LEN));
        FILE *v2f = fopen("test-cognition-v2.dat", "wb");
        assert(v2f != NULL);
        assert(fwrite(v2, 1, sizeof v2, v2f) == sizeof v2);
        assert(fclose(v2f) == 0);
        memset(&restored, 0xA5, sizeof restored);
        assert(cognition_load(&restored, "test-cognition-v2.dat") == 0);
        assert(restored.agency_enabled == 0 && restored.agency_budget == 0);
        assert(restored.goals[0].status == 1 && restored.plans[0].current_step == 0);
        assert(restored.agency_decision_count == 0);

        unsigned char v1[COG_TEST_HEADER_LEN + COG_TEST_V1_PAYLOAD_LEN];
        memcpy(v1, v2, COG_TEST_HEADER_LEN);
        test_put_u32(v1 + 8, 1);
        test_put_u32(v1 + 12, COG_TEST_V1_PAYLOAD_LEN);
        unsigned char *v1_payload = v1 + COG_TEST_HEADER_LEN;
        memcpy(v1_payload, v2 + COG_TEST_HEADER_LEN, COG_TEST_COUNTER_OFF);
        memcpy(v1_payload + COG_TEST_COUNTER_OFF,
               v2 + COG_TEST_HEADER_LEN + COG_TEST_COUNTER_OFF + 8,
               COG_TEST_V2_PAYLOAD_LEN - COG_TEST_COUNTER_OFF - 8);
        test_put_u32(v1 + 16, test_fnv1a(v1_payload, COG_TEST_V1_PAYLOAD_LEN));
        FILE *wf = fopen("test-cognition-v1.dat", "wb");
        assert(wf != NULL);
        assert(fwrite(v1, 1, sizeof v1, wf) == sizeof v1);
        assert(fclose(wf) == 0);
        memset(&restored, 0xA5, sizeof restored);
        assert(cognition_load(&restored, "test-cognition-v1.dat") == 0);
        assert(restored.predictions_scored == 0);
        assert(restored.predictions_correct == 0);
        assert(restored.agency_decision_count == 0);
        assert(restored.cycles == 42);
        assert(restored.curiosity_level > 0.72f && restored.curiosity_level < 0.74f);
        remove("test-cognition-v1.dat");
        remove("test-cognition-v2.dat");
        remove("test-cognition-v3.dat");
    }
    before = restored;
    FILE *f = fopen("test-cognition.dat", "r+b");
    assert(f != NULL);
    assert(fseek(f, 22, SEEK_SET) == 0);
    int ch = fgetc(f);
    assert(ch != EOF);
    assert(fseek(f, 22, SEEK_SET) == 0);
    assert(fputc(ch ^ 0x40, f) != EOF);
    assert(fclose(f) == 0);
    assert(cognition_load(&restored, "test-cognition.dat") == -1);
    assert(memcmp(&restored, &before, sizeof restored) == 0);

    assert(cognition_load(&restored, "missing-cognition.dat") == -1);
    remove("test-cognition.dat");
    remove("test-cognition.dat.tmp");
    return 0;
}
