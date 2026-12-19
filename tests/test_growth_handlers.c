/* Dummy-handler tranche 36: growth-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates an aspiration, idea, improvement,
 * offspring, threat, or budget, and nothing is aspired
 * to, created, developed, practiced, reproduced,
 * threatened, or budgeted by message. */
#include "aspirations.h"
#include "creativity.h"
#include "improve.h"
#include "reproduction.h"
#include "self_preservation.h"
#include "resource_budget.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void reject_all_types(int (*handler)(const Message*),
                             const void* payload, size_t size) {
    Message msg = notify(payload, size);
    msg.type = MSG_REQUEST;
    assert(handler(&msg) == -1);
    msg = notify(payload, size - 1);
    assert(handler(&msg) == -1);
    msg = notify(payload, size);
    msg.size = size + 1;
    assert(handler(&msg) == -1);
    assert(handler(NULL) == -1);
}

static void test_aspirations(void) {
    assert(sizeof(AspirationsReportMsg) <= MAX_MESSAGE_SIZE);
    AspirationsState* s = aspirations_module_state();
    aspirations_init(s);
    assert(s->aspiration_count == 0 && s->hope_index == 0.0f);
    assert(s->ambition_level == 0.0f && s->timeline_horizon == 0);
    assert(aspirations_progress(s) == -1.0f);
    assert(aspirations_get_fulfillment(NULL) == -1.0f);

    AspirationsReportMsg good = {3, 0.25f, 0.75f, 90};
    Message msg = notify(&good, sizeof(good));
    assert(aspirations_handle_message(&msg) == 0);
    assert(s->aspiration_count == 3 && s->hope_index == 0.25f);
    assert(s->ambition_level == 0.75f && s->timeline_horizon == 90);

    AspirationsReportMsg bad = good;
    bad.hope_index = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(aspirations_handle_message(&msg) == -1);
    bad = good;
    bad.ambition_level = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(aspirations_handle_message(&msg) == -1);
    bad = good;
    bad.aspiration_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(aspirations_handle_message(&msg) == -1);
    bad = good;
    bad.timeline_horizon = -1;
    msg = notify(&bad, sizeof(bad));
    assert(aspirations_handle_message(&msg) == -1);
    assert(s->aspiration_count == 3 && s->hope_index == 0.25f);
    reject_all_types(aspirations_handle_message, &good, sizeof(good));

    aspirations_add(s, "learn");
    assert(s->aspiration_count == 4 && s->hope_index == 0.25f);
    aspirations_add(s, "");
    aspirations_add(s, NULL);
    aspirations_add(NULL, "learn");
    assert(s->aspiration_count == 4);
    for (int i = 0; i < 200; i++) aspirations_run(s);
    assert(s->aspiration_count == 4 && s->hope_index == 0.25f);
    assert(s->ambition_level == 0.75f);
    aspirations_cleanup(s);
    assert(s->aspiration_count == 0 && s->hope_index == 0.0f);
    aspirations_init(NULL);
}

static void test_creativity(void) {
    assert(sizeof(CreativityReportMsg) <= MAX_MESSAGE_SIZE);
    CreativityState* s = creativity_module_state();
    creativity_init(s);
    assert(s->idea_count == 0 && s->creativity_level == 0.0f);
    assert(s->mode == CREATIVE_NONE && s->brainstorming == 0);

    CreativityReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.idea, "reported idea");
    good.quality = 0.4f;
    good.novelty = -1.0f;
    good.developed = 1;
    good.created_at = 1700000000;
    good.mode = CREATIVE_DIVERGENT;
    good.creativity_level = 0.6f;
    good.brainstorming = 1;
    Message msg = notify(&good, sizeof(good));
    assert(creativity_handle_message(&msg) == 0);
    assert(s->idea_count == 1);
    assert(strcmp(s->ideas[0].idea, "reported idea") == 0);
    assert(s->ideas[0].quality == 0.4f);
    assert(s->ideas[0].novelty == -1.0f);
    assert(s->ideas[0].developed == 1);
    assert(s->ideas[0].created_at == 1700000000);
    assert(s->mode == CREATIVE_DIVERGENT);
    assert(s->creativity_level == 0.6f && s->brainstorming == 1);
    /* Duplicate rejects, state untouched. */
    assert(creativity_handle_message(&msg) == -1);
    assert(s->idea_count == 1);

    CreativityReportMsg bad = good;
    strcpy(bad.idea, "other");
    bad.quality = 2.0f;
    msg = notify(&bad, sizeof(bad));
    assert(creativity_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.idea, "other");
    bad.mode = 99;
    msg = notify(&bad, sizeof(bad));
    assert(creativity_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.idea, "other");
    bad.brainstorming = 2;
    msg = notify(&bad, sizeof(bad));
    assert(creativity_handle_message(&msg) == -1);
    bad = good;
    memset(bad.idea, 0, sizeof(bad.idea));
    msg = notify(&bad, sizeof(bad));
    assert(creativity_handle_message(&msg) == -1);
    assert(s->idea_count == 1 && s->creativity_level == 0.6f);
    reject_all_types(creativity_handle_message, &good, sizeof(good));

    /* Totals-only report. */
    CreativityReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.mode = CREATIVE_CONVERGENT;
    totals.creativity_level = 0.3f;
    msg = notify(&totals, sizeof(totals));
    assert(creativity_handle_message(&msg) == 0);
    assert(s->idea_count == 1 && s->mode == CREATIVE_CONVERGENT);
    assert(s->creativity_level == 0.3f && s->brainstorming == 0);

    assert(creativity_add_idea(s, "explicit") == 0);
    assert(s->ideas[1].quality == -1.0f);
    assert(s->ideas[1].novelty == -1.0f);
    assert(creativity_add_idea(s, "explicit") == -1);
    assert(creativity_add_idea(s, "") == -1);
    assert(creativity_add_idea(NULL, "x") == -1);
    char long_idea[80];
    memset(long_idea, 'a', sizeof(long_idea) - 1);
    long_idea[sizeof(long_idea) - 1] = '\0';
    assert(creativity_add_idea(s, long_idea) == -1);
    assert(s->idea_count == 2);

    assert(creativity_associate(s, "explicit", "reported idea",
                                0.5f) == 0);
    assert(creativity_associate(s, "explicit", "reported idea",
                                0.5f) == -1);
    assert(creativity_associate(s, "a", "b", 1.5f) == -1);
    assert(creativity_associate(s, "a", NULL, 0.5f) == -1);
    assert(s->association_count == 1);

    creativity_set_mode(s, CREATIVE_TRANSFORMATIONAL);
    assert(s->mode == CREATIVE_TRANSFORMATIONAL);
    creativity_set_mode(s, (CreativeMode)99);
    creativity_set_mode(NULL, CREATIVE_NONE);
    assert(s->mode == CREATIVE_TRANSFORMATIONAL);

    assert(creativity_develop(s, "explicit") != NULL);
    assert(s->ideas[1].developed == 1);
    assert(s->ideas[1].quality == -1.0f);
    assert(creativity_develop(s, "unknown") == NULL);
    assert(creativity_develop(NULL, "explicit") == NULL);

    for (int i = 0; i < 200; i++) creativity_run(s);
    assert(s->idea_count == 2 && s->creativity_level == 0.3f);
    creativity_cleanup(s);
    assert(s->idea_count == 0 && s->association_count == 0);
    creativity_init(NULL);
}

static void test_improve(void) {
    assert(sizeof(ImproveReportMsg) <= MAX_MESSAGE_SIZE);
    ImproveState* s = improve_module_state();
    improve_init(s);
    assert(s->improvement_rate == 0.0f && s->skill_level == 0.0f);
    assert(s->practice_count == 0 && s->last_improvement == 0.0f);
    assert(improve_get_skill(NULL) == -1.0f);
    assert(improve_get_rate(NULL) == -1.0f);

    ImproveReportMsg good = {0.05f, 0.4f, 7, 1700000000.0f};
    Message msg = notify(&good, sizeof(good));
    assert(improve_handle_message(&msg) == 0);
    assert(s->improvement_rate == 0.05f && s->skill_level == 0.4f);
    assert(s->practice_count == 7);
    assert(improve_get_skill(s) == 0.4f);
    assert(improve_get_rate(s) == 0.05f);

    ImproveReportMsg bad = good;
    bad.skill_level = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(improve_handle_message(&msg) == -1);
    bad = good;
    bad.improvement_rate = -0.1f;
    msg = notify(&bad, sizeof(bad));
    assert(improve_handle_message(&msg) == -1);
    bad = good;
    bad.practice_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(improve_handle_message(&msg) == -1);
    bad = good;
    bad.last_improvement = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(improve_handle_message(&msg) == -1);
    assert(s->practice_count == 7 && s->skill_level == 0.4f);
    reject_all_types(improve_handle_message, &good, sizeof(good));

    improve_practice(s);
    assert(s->practice_count == 8);
    assert(s->skill_level == 0.4f && s->improvement_rate == 0.05f);
    assert(s->last_improvement > 0.0f);
    improve_practice(NULL);
    for (int i = 0; i < 200; i++) improve_run(s);
    assert(s->practice_count == 8 && s->improvement_rate == 0.05f);
    improve_cleanup(s);
    assert(s->practice_count == 0 && s->skill_level == 0.0f);
    improve_init(NULL);
}

static void test_reproduction(void) {
    assert(sizeof(ReproductionReportMsg) <= MAX_MESSAGE_SIZE);
    ReproductionState* s = reproduction_module_state();
    reproduction_init(s);
    assert(s->is_parent == 0 && s->offspring_count == 0);
    assert(s->fitness == 0.0f && s->last_reproduction == 0);
    assert(s->reproduction_enabled == 0);
    assert(reproduction_get_offspring_count(NULL) == -1);

    ReproductionReportMsg good = {1, 2, 0.8f, 1700000000, 1};
    Message msg = notify(&good, sizeof(good));
    assert(reproduction_handle_message(&msg) == 0);
    assert(s->is_parent == 1 && s->offspring_count == 2);
    assert(s->fitness == 0.8f);
    assert(s->last_reproduction == 1700000000);
    assert(s->reproduction_enabled == 1);
    assert(reproduction_get_offspring_count(s) == 2);

    ReproductionReportMsg bad = good;
    bad.is_parent = 0;
    msg = notify(&bad, sizeof(bad));
    assert(reproduction_handle_message(&msg) == -1);
    bad = good;
    bad.offspring_count = MAX_OFFSPRING + 1;
    msg = notify(&bad, sizeof(bad));
    assert(reproduction_handle_message(&msg) == -1);
    bad = good;
    bad.last_reproduction = 0;
    msg = notify(&bad, sizeof(bad));
    assert(reproduction_handle_message(&msg) == -1);
    bad = good;
    bad.fitness = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(reproduction_handle_message(&msg) == -1);
    bad = good;
    bad.reproduction_enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(reproduction_handle_message(&msg) == -1);
    assert(s->offspring_count == 2 && s->fitness == 0.8f);
    reject_all_types(reproduction_handle_message, &good,
                     sizeof(good));

    /* Attempt refused even when reported enabled and fit. */
    assert(reproduction_attempt(s) == 0);
    assert(reproduction_attempt(NULL) == 0);
    assert(s->offspring_count == 2);
    for (int i = 0; i < 200; i++) reproduction_run(s);
    assert(s->offspring_count == 2 && s->fitness == 0.8f);
    reproduction_cleanup(s);
    assert(s->offspring_count == 0 && s->reproduction_enabled == 0);
    reproduction_init(NULL);
}

static void test_self_preservation(void) {
    assert(sizeof(SelfPreservationReportMsg) <= MAX_MESSAGE_SIZE);
    SelfPreservationState* s = self_preservation_module_state();
    self_preservation_init(s);
    assert(s->survival_instinct == 0.0f && s->caution_level == 0.0f);
    assert(s->integrity == 0.0f && s->threat_count == 0);
    assert(s->rule_count == 0 && s->last_threat_assessment == 0);
    assert(self_preservation_get_integrity(NULL) == -1.0f);
    assert(self_preservation_assess(s) == -1.0f);
    assert(s->caution_level == 0.0f);

    SelfPreservationReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.description, "reported threat");
    good.severity = 0.8f;
    good.proximity = 0.5f;
    good.detected = 1700000000;
    good.active = 1;
    good.survival_instinct = 0.9f;
    good.caution_level = 0.4f;
    good.integrity = 0.95f;
    good.last_threat_assessment = 1700000100;
    Message msg = notify(&good, sizeof(good));
    assert(self_preservation_handle_message(&msg) == 0);
    assert(s->threat_count == 1);
    assert(strcmp(s->threats[0].description, "reported threat") == 0);
    assert(s->threats[0].severity == 0.8f);
    assert(s->threats[0].proximity == 0.5f);
    assert(s->survival_instinct == 0.9f && s->integrity == 0.95f);
    assert(self_preservation_handle_message(&msg) == -1);
    assert(s->threat_count == 1);

    SelfPreservationReportMsg bad = good;
    strcpy(bad.description, "other");
    bad.severity = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(self_preservation_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.description, "other");
    bad.proximity = -0.5f;
    msg = notify(&bad, sizeof(bad));
    assert(self_preservation_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.description, "other");
    bad.active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(self_preservation_handle_message(&msg) == -1);
    bad = good;
    memset(bad.description, 0, sizeof(bad.description));
    msg = notify(&bad, sizeof(bad));
    assert(self_preservation_handle_message(&msg) == -1);
    assert(s->threat_count == 1 && s->integrity == 0.95f);
    reject_all_types(self_preservation_handle_message, &good,
                     sizeof(good));

    /* Exact assessment: 0.8 * 0.5 = 0.4. */
    float assessed = self_preservation_assess(s);
    assert(fabsf(assessed - 0.4f) < 0.0001f);
    assert(s->caution_level == assessed);
    assert(s->last_threat_assessment > 0);
    assert(self_preservation_assess(NULL) == -1.0f);

    assert(self_preservation_add_threat(s, "explicit", 0.2f) == 0);
    assert(s->threats[1].proximity == -1.0f);
    assert(s->integrity == 0.95f);
    assert(self_preservation_add_threat(s, "explicit", 0.2f) == -1);
    assert(self_preservation_add_threat(s, "x", 2.0f) == -1);
    assert(self_preservation_add_threat(NULL, "x", 0.5f) == -1);
    assert(s->threat_count == 2);

    assert(self_preservation_add_rule(s, "avoid fire", 0.9f) == 0);
    assert(self_preservation_add_rule(s, "avoid fire", 0.9f) == -1);
    assert(self_preservation_add_rule(s, "x", -1.0f) == -1);
    assert(s->rule_count == 1);

    assert(self_preservation_should_avoid(
               s, "a reported threat approaches") == 1);
    assert(self_preservation_should_avoid(s, "fire") == 1);
    assert(s->rules[0].times_fired == 1);
    assert(self_preservation_should_avoid(s, "calm") == 0);
    assert(self_preservation_should_avoid(s, "") == 0);
    assert(self_preservation_should_avoid(NULL, "fire") == 0);
    assert(self_preservation_get_integrity(s) == 0.95f);

    for (int i = 0; i < 200; i++) self_preservation_run(s);
    assert(s->threats[0].proximity == 0.5f);
    assert(s->threats[0].active == 1 && s->integrity == 0.95f);
    self_preservation_cleanup(s);
    assert(s->threat_count == 0 && s->rule_count == 0);
    self_preservation_init(NULL);
}

static void test_resource_budget(void) {
    assert(sizeof(ResourceBudgetReportMsg) <= MAX_MESSAGE_SIZE);
    ResourceBudgetState* s = resource_budget_module_state();
    resource_budget_init(s);
    assert(s->entry_count == 0 && s->violations == 0);

    ResourceBudgetReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.module_name, "reported");
    good.tick_budget = 10;
    good.ticks_used = 3;
    good.message_budget = 5;
    good.messages_used = 5;
    good.mutation_budget = 2;
    good.mutations_used = 0;
    good.violations = 4;
    Message msg = notify(&good, sizeof(good));
    assert(resource_budget_handle_message(&msg) == 0);
    assert(s->entry_count == 1 && s->violations == 4);
    assert(s->entries[0].tick_budget == 10);
    assert(s->entries[0].ticks_used == 3);
    assert(resource_budget_handle_message(&msg) == -1);
    assert(s->entry_count == 1);

    ResourceBudgetReportMsg bad = good;
    strcpy(bad.module_name, "other");
    bad.tick_budget = -1;
    msg = notify(&bad, sizeof(bad));
    assert(resource_budget_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.module_name, "other");
    bad.violations = -1;
    msg = notify(&bad, sizeof(bad));
    assert(resource_budget_handle_message(&msg) == -1);
    bad = good;
    memset(bad.module_name, 0, sizeof(bad.module_name));
    msg = notify(&bad, sizeof(bad));
    assert(resource_budget_handle_message(&msg) == -1);
    assert(s->entry_count == 1 && s->violations == 4);
    reject_all_types(resource_budget_handle_message, &good,
                     sizeof(good));

    assert(resource_budget_consume_tick(s, "reported") == 0);
    assert(s->entries[0].ticks_used == 4);
    assert(resource_budget_consume_message(s, "reported") == -1);
    assert(s->violations == 5);
    assert(s->entries[0].messages_used == 5);
    assert(resource_budget_consume_mutation(s, "unknown") == -1);
    assert(s->violations == 5);

    assert(resource_budget_set(s, "explicit", 1, 1, 1) == 0);
    assert(resource_budget_set(s, "explicit", 2, 2, 2) == 0);
    assert(s->entry_count == 2 && s->entries[1].tick_budget == 2);
    assert(resource_budget_set(s, "explicit", -1, 1, 1) == -1);
    assert(resource_budget_set(s, "", 1, 1, 1) == -1);
    assert(resource_budget_set(NULL, "x", 1, 1, 1) == -1);
    char long_name[40];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(resource_budget_set(s, long_name, 1, 1, 1) == -1);
    assert(s->entry_count == 2);

    /* A tick starts a new cycle exactly. */
    resource_budget_run(s);
    assert(s->entries[0].ticks_used == 0);
    assert(s->entries[0].messages_used == 0);
    assert(s->entries[0].tick_budget == 10);
    assert(s->violations == 5);
    resource_budget_run(NULL);
    resource_budget_cleanup(s);
    assert(s->entry_count == 0 && s->violations == 0);
    resource_budget_init(NULL);
}

int main(void) {
    test_aspirations();
    test_creativity();
    test_improve();
    test_reproduction();
    test_self_preservation();
    test_resource_budget();
    printf("test_growth_handlers: OK\n");
    return 0;
}
