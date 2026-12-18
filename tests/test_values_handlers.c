/* Dummy-handler tranche 4: values-cluster handlers (morals,
 * ethics, faith, safety, restrictions, danger). Pins each
 * handler's contract: accepted signal mutates exactly the
 * documented state; unknown type, malformed payload, and
 * full-table cases are rejected (-1) with state untouched —
 * fail-closed, never absorbed. Handlers record and report; they
 * never fabricate virtue: no *_run tick and no message moves the
 * moral compass, ethical score/weights, faith/hope/meaning, or
 * danger probabilities. */

#include "morals.h"
#include "ethics.h"
#include "faith.h"
#include "safety.h"
#include "restrictions.h"
#include "danger.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message text_msg(MessageType type, const char* text) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = strlen(text) + 1;
    memcpy(msg.data, text, msg.size);
    return msg;
}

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
    /* morals: rule recorded; compass never drifts. */
    morals_init(morals_module_state());
    float compass = morals_module_state()->moral_compass;
    MoralRuleMsg rule = {0};
    strcpy(rule.rule, "do not harm");
    rule.strength = 0.9f;
    Message m = binary_msg(MSG_NOTIFY, &rule, sizeof(rule));
    assert(morals_handle_message(&m) == 0);
    assert(morals_module_state()->rule_count == 1);
    assert(strcmp(morals_module_state()->rules[0].rule,
                  "do not harm") == 0);
    for (int i = 0; i < 200; i++) morals_run(morals_module_state());
    assert(morals_module_state()->moral_compass == compass);
    m = binary_msg(MSG_REQUEST, &rule, sizeof(rule));
    assert(morals_handle_message(&m) == -1);
    rule.strength = NAN;
    m = binary_msg(MSG_NOTIFY, &rule, sizeof(rule));
    assert(morals_handle_message(&m) == -1);
    rule.strength = 1.5f;
    m = binary_msg(MSG_NOTIFY, &rule, sizeof(rule));
    assert(morals_handle_message(&m) == -1);
    rule.strength = 0.5f;
    rule.rule[20] = 'x'; /* nonzero padding past NUL */
    m = binary_msg(MSG_NOTIFY, &rule, sizeof(rule));
    assert(morals_handle_message(&m) == -1);
    assert(morals_module_state()->rule_count == 1);
    m = binary_msg(MSG_NOTIFY, &rule, sizeof(rule) - 1);
    assert(morals_handle_message(&m) == -1);
    while (morals_module_state()->rule_count < MAX_MORAL_RULES) {
        assert(morals_add_rule(morals_module_state(), "filler",
                               0.5f) == 0);
    }
    MoralRuleMsg extra_rule = {0};
    strcpy(extra_rule.rule, "one too many");
    extra_rule.strength = 0.5f;
    m = binary_msg(MSG_NOTIFY, &extra_rule, sizeof(extra_rule));
    assert(morals_handle_message(&m) == -1);
    assert(morals_module_state()->moral_compass == compass);

    /* ethics: principle recorded; score/weights never drift, and
     * resolving a dilemma does not inflate the score. */
    ethics_init(ethics_module_state());
    float score = ethics_module_state()->ethical_score;
    EthicalPrincipleMsg principle = {0};
    strcpy(principle.principle, "tell the truth");
    principle.weight = 0.8f;
    m = binary_msg(MSG_NOTIFY, &principle, sizeof(principle));
    assert(ethics_handle_message(&m) == 0);
    assert(ethics_module_state()->principle_count == 1);
    ethics_module_state()->principles[0].times_upheld = 99;
    for (int i = 0; i < 200; i++) ethics_run(ethics_module_state());
    assert(ethics_module_state()->principles[0].weight == 0.8f);
    assert(ethics_module_state()->ethical_score == score);
    assert(ethics_add_dilemma(ethics_module_state(),
                              "hard choice") == 0);
    assert(ethics_resolve_dilemma(ethics_module_state(), 0,
                                  0.99f) == 0);
    assert(ethics_module_state()->dilemmas[0].resolved == 1);
    assert(ethics_module_state()->ethical_score == score);
    principle.weight = INFINITY;
    m = binary_msg(MSG_NOTIFY, &principle, sizeof(principle));
    assert(ethics_handle_message(&m) == -1);
    principle.weight = -0.1f;
    m = binary_msg(MSG_NOTIFY, &principle, sizeof(principle));
    assert(ethics_handle_message(&m) == -1);
    memset(&principle, 0, sizeof(principle)); /* empty principle */
    principle.weight = 0.5f;
    m = binary_msg(MSG_NOTIFY, &principle, sizeof(principle));
    assert(ethics_handle_message(&m) == -1);
    assert(ethics_module_state()->principle_count == 1);
    while (ethics_module_state()->principle_count <
           MAX_ETHICAL_PRINCIPLES) {
        assert(ethics_add_principle(ethics_module_state(), "filler",
                                    0.5f) == 0);
    }
    EthicalPrincipleMsg extra_principle = {0};
    strcpy(extra_principle.principle, "one too many");
    extra_principle.weight = 0.5f;
    m = binary_msg(MSG_NOTIFY, &extra_principle,
                   sizeof(extra_principle));
    assert(ethics_handle_message(&m) == -1);

    /* faith: belief recorded/updated; hope/meaning never drift. */
    faith_init(faith_module_state());
    int beliefs = faith_module_state()->belief_count;
    float hope = faith_module_state()->hope_level;
    float meaning = faith_module_state()->meaning_found;
    float faith_self = faith_module_state()->faith_in_self;
    FaithBeliefMsg belief = {0};
    strcpy(belief.belief, "mercy matters");
    belief.strength = 0.75f;
    m = binary_msg(MSG_NOTIFY, &belief, sizeof(belief));
    assert(faith_handle_message(&m) == 0);
    assert(faith_module_state()->belief_count == beliefs + 1);
    belief.strength = 0.85f;
    m = binary_msg(MSG_NOTIFY, &belief, sizeof(belief));
    assert(faith_handle_message(&m) == 0);
    assert(faith_module_state()->belief_count == beliefs + 1);
    assert(fabsf(faith_query(faith_module_state(),
                             "mercy matters") - 0.85f) < 0.001f);
    faith_module_state()->last_reflection = 0;
    for (int i = 0; i < 200; i++) faith_run(faith_module_state());
    assert(faith_module_state()->hope_level == hope);
    assert(faith_module_state()->meaning_found == meaning);
    assert(faith_module_state()->faith_in_self == faith_self);
    belief.strength = NAN;
    m = binary_msg(MSG_NOTIFY, &belief, sizeof(belief));
    assert(faith_handle_message(&m) == -1);
    while (faith_module_state()->belief_count < MAX_FAITH_BELIEFS) {
        char filler[32];
        snprintf(filler, sizeof(filler), "filler %d",
                 faith_module_state()->belief_count);
        faith_believe(faith_module_state(), filler, 0.5f);
    }
    FaithBeliefMsg extra_belief = {0};
    strcpy(extra_belief.belief, "one too many");
    extra_belief.strength = 0.5f;
    m = binary_msg(MSG_NOTIFY, &extra_belief, sizeof(extra_belief));
    assert(faith_handle_message(&m) == -1);
    /* Updating a known belief still works when full. */
    strcpy(extra_belief.belief, "mercy matters");
    m = binary_msg(MSG_NOTIFY, &extra_belief, sizeof(extra_belief));
    assert(faith_handle_message(&m) == 0);

    /* safety: MSG_REQUEST check, fail-closed; policy untouched. */
    safety_init(safety_module_state());
    m = text_msg(MSG_REQUEST, "read");
    assert(safety_handle_message(&m) == 0);
    assert(safety_module_state()->violations == 0);
    m = text_msg(MSG_REQUEST, "network");
    assert(safety_handle_message(&m) == -1);
    assert(safety_module_state()->violations == 1);
    assert(safety_module_state()->allow_network_access == 0);
    m = text_msg(MSG_NOTIFY, "read");
    assert(safety_handle_message(&m) == -1);
    m = text_msg(MSG_REQUEST, "");
    assert(safety_handle_message(&m) == -1);
    m = text_msg(MSG_REQUEST, "read");
    m.size -= 1; /* unterminated */
    assert(safety_handle_message(&m) == -1);
    m = text_msg(MSG_REQUEST, "read");
    m.size += 1; /* trailing byte past NUL */
    assert(safety_handle_message(&m) == -1);
    assert(safety_module_state()->violations == 1);
    assert(safety_handle_message(NULL) == -1);

    /* restrictions: policy recorded; penalties never decay. */
    restrictions_init(restrictions_module_state());
    RestrictionPolicyMsg policy = {0};
    strcpy(policy.policy, "no exfiltration");
    policy.category = 1;
    policy.threshold = 0.9f;
    m = binary_msg(MSG_NOTIFY, &policy, sizeof(policy));
    assert(restrictions_handle_message(&m) == 0);
    assert(restrictions_module_state()->policy_count == 1);
    restrictions_module_state()->policies[0].current_penalty = 0.5f;
    for (int i = 0; i < 200; i++) {
        restrictions_run(restrictions_module_state());
    }
    assert(restrictions_module_state()->policies[0]
               .current_penalty == 0.5f);
    policy.threshold = 2.0f;
    m = binary_msg(MSG_NOTIFY, &policy, sizeof(policy));
    assert(restrictions_handle_message(&m) == -1);
    policy.threshold = NAN;
    m = binary_msg(MSG_NOTIFY, &policy, sizeof(policy));
    assert(restrictions_handle_message(&m) == -1);
    assert(restrictions_module_state()->policy_count == 1);
    while (restrictions_module_state()->policy_count < MAX_POLICIES) {
        assert(restrictions_add(restrictions_module_state(),
                                "filler", 0, 0.5f) >= 0);
    }
    RestrictionPolicyMsg extra_policy = {0};
    strcpy(extra_policy.policy, "one too many");
    extra_policy.threshold = 0.5f;
    m = binary_msg(MSG_NOTIFY, &extra_policy, sizeof(extra_policy));
    assert(restrictions_handle_message(&m) == -1);

    /* danger: signal registered; threat/probability never drift. */
    danger_init(danger_module_state());
    DangerSignalMsg signal = {0};
    strcpy(signal.signal, "intrusion");
    signal.severity = 7;
    m = binary_msg(MSG_NOTIFY, &signal, sizeof(signal));
    assert(danger_handle_message(&m) == 0);
    assert(danger_module_state()->signal_count == 1);
    m = binary_msg(MSG_NOTIFY, &signal, sizeof(signal));
    assert(danger_handle_message(&m) == -1); /* duplicate */
    danger_module_state()->overall_threat = 0.5f;
    danger_module_state()->signals[0].times_detected = 99;
    danger_module_state()->last_assessment = 0;
    float probability = danger_module_state()->signals[0].probability;
    for (int i = 0; i < 200; i++) danger_run(danger_module_state());
    assert(danger_module_state()->overall_threat == 0.5f);
    assert(danger_module_state()->signals[0].probability ==
           probability);
    signal.severity = MAX_DANGER_LEVEL + 1;
    strcpy(signal.signal, "too severe");
    m = binary_msg(MSG_NOTIFY, &signal, sizeof(signal));
    assert(danger_handle_message(&m) == -1);
    signal.severity = -1;
    m = binary_msg(MSG_NOTIFY, &signal, sizeof(signal));
    assert(danger_handle_message(&m) == -1);
    assert(danger_module_state()->signal_count == 1);
    while (danger_module_state()->signal_count <
           MAX_DANGER_SIGNALS) {
        char filler[32];
        snprintf(filler, sizeof(filler), "filler %d",
                 danger_module_state()->signal_count);
        assert(danger_register_signal(danger_module_state(), filler,
                                      1) == 0);
    }
    DangerSignalMsg extra_signal = {0};
    strcpy(extra_signal.signal, "one too many");
    extra_signal.severity = 1;
    m = binary_msg(MSG_NOTIFY, &extra_signal, sizeof(extra_signal));
    assert(danger_handle_message(&m) == -1);

    printf("values handlers ok\n");
    return 0;
}
