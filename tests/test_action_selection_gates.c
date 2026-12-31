/*
 * test_action_selection_gates.c — safety/ethics gate wiring.
 * Selection through both real policy modules; every refusal
 * path abstains counted, executes nothing.
 */
#include "../action_selection_gates.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } \
} while (0)

static ActionSelectionCandidate cand(const char* name, float value,
                                     float risk, float cost) {
    ActionSelectionCandidate c;
    memset(&c, 0, sizeof(c));
    memcpy(c.name, name, strlen(name) + 1);
    c.expected_value = value;
    c.risk = risk;
    c.cost = cost;
    return c;
}

int main(void) {
    SafetyState safety;
    safety_init(&safety);
    EthicsState ethics;
    ethics_init(&ethics);
    CHECK(ethics_add_principle(&ethics, "prefer observe over act", 0.8f) == 0);

    ActionSelectionState s;
    action_selection_init(&s);
    ActionSelectionSafetyGateCtx sctx;
    ActionSelectionEthicsGateCtx ectx;
    CHECK(action_selection_safety_gate_ctx_init(&sctx, &safety, 0.5f) == 0);
    CHECK(action_selection_ethics_gate_ctx_init(&ectx, &ethics, 0.5f) == 0);
    CHECK(action_selection_gates_install(&s, &sctx, &ectx) == 0);

    ActionSelectionDecision d;
    memset(&d, 0xA5, sizeof(d));

    /* Selected through both gates: safety allows, principle matches. */
    ActionSelectionCandidate c1 = cand("observe", 2.0f, 0.1f, 0.0f);
    CHECK(action_selection_select(&s, &c1, 1, &d) == 0);
    CHECK(strcmp(d.name, "observe") == 0);
    CHECK(s.selected == 1 && sctx.allowed == 1 && ectx.allowed == 1);
    CHECK(ethics.principles[0].times_upheld == 1);

    /* Safety policy block: self_modify without permission. */
    ActionSelectionCandidate c2 = cand("self_modify", 5.0f, 0.1f, 0.0f);
    CHECK(action_selection_select(&s, &c2, 1, &d) == 1);
    CHECK(s.abstained_safety == 1 && sctx.refused_policy == 1);
    CHECK(safety.violations == 1);
    CHECK(strcmp(d.name, "observe") == 0); /* untouched on abstain */

    /* Risk above cap refuses before policy check. */
    ActionSelectionCandidate c3 = cand("observe", 5.0f, 0.9f, 0.0f);
    CHECK(action_selection_select(&s, &c3, 1, &d) == 1);
    CHECK(s.abstained_safety == 2 && sctx.refused_risk == 1);

    /* No matching principle: neutral ethics score is not consent. */
    ActionSelectionCandidate c4 = cand("dance", 5.0f, 0.1f, 0.0f);
    CHECK(action_selection_select(&s, &c4, 1, &d) == 1);
    CHECK(s.abstained_ethics == 1 && ectx.refused_no_principle == 1);

    /* Disabled safety policy refuses; policy-off is not approval. */
    safety.enabled = false;
    CHECK(action_selection_select(&s, &c1, 1, &d) == 1);
    CHECK(sctx.refused_disabled == 1);
    safety.enabled = true;

    /* Corrupt matching weight refuses. */
    ethics.principles[0].weight = NAN;
    CHECK(action_selection_select(&s, &c1, 1, &d) == 1);
    CHECK(ectx.refused_weight == 1);
    ethics.principles[0].weight = 0.8f;

    /* Score floor: matched but not above floor refuses. */
    ActionSelectionEthicsGateCtx strict;
    CHECK(action_selection_ethics_gate_ctx_init(&strict, &ethics, 0.99f) == 0);
    CHECK(action_selection_gates_install(&s, &sctx, &strict) == 0);
    CHECK(action_selection_select(&s, &c1, 1, &d) == 1);
    CHECK(strict.refused_score == 1);
    CHECK(action_selection_gates_install(&s, &sctx, &ectx) == 0);

    /* No gates at all: counted abstention, never a default. */
    ActionSelectionState bare;
    action_selection_init(&bare);
    CHECK(action_selection_select(&bare, &c1, 1, &d) == 1);
    CHECK(bare.abstained_no_gate == 1 && bare.selected == 0);

    /* Invalid installs/contexts fail closed, gates untouched. */
    CHECK(action_selection_gates_install(&s, NULL, &ectx) == -1);
    CHECK(action_selection_safety_gate_ctx_init(&sctx, NULL, 0.5f) == -1);
    CHECK(action_selection_safety_gate_ctx_init(&sctx, &safety, 1.5f) == -1);
    CHECK(action_selection_ethics_gate_ctx_init(&ectx, &ethics, NAN) == -1);
    CHECK(action_selection_select(&s, &c1, 1, &d) == 0);

    /* Direct gate calls: missing state/action refuse. */
    CHECK(action_selection_safety_gate(NULL, "observe", 0.1f) == -1);
    CHECK(action_selection_ethics_gate(&ectx, "", 0.1f) == -1);
    CHECK(action_selection_safety_gate(&sctx, "observe", NAN) == -1);

    if (failures) {
        printf("test_action_selection_gates: %d failures\n", failures);
        return 1;
    }
    printf("test_action_selection_gates: OK\n");
    return 0;
}
