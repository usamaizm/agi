/* perception_fusion + action_selection: bounded fusion with
 * counted rejects/abstention; gated selection, fail-closed. */
#include "perception_fusion.h"
#include "action_selection.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int allow_gate(void* ctx, const char* action, float risk) {
    (void)ctx; (void)action; (void)risk; return 0;
}
static int refuse_gate(void* ctx, const char* action, float risk) {
    (void)ctx; (void)action; (void)risk; return -1;
}

int main(void) {
    PerceptionFusionState pf;
    perception_fusion_init(&pf);
    PerceptionFusionResult r;
    memset(&r, 0xA5, sizeof(r));
    /* No channels: abstain, out untouched. */
    assert(perception_fusion_fuse(&pf, 1000, &r) == 1);
    assert(pf.abstained == 1);
    assert(perception_fusion_add_channel(&pf, "vision_front", 1.0f, 500) == 0);
    assert(perception_fusion_add_channel(&pf, "lidar_top", 0.5f, 500) == 0);
    assert(perception_fusion_add_channel(&pf, "bad", 0.0f, 500) == -1);
    assert(perception_fusion_add_channel(&pf, "bad", 1.5f, 500) == -1);
    assert(perception_fusion_configure(&pf, 2, 0.5f, 2.0f) == 0);
    /* Counted rejects. */
    assert(perception_fusion_sample(&pf, "nope", 1.0f, 1.0f, 1000) == -1);
    assert(perception_fusion_sample(&pf, "vision_front", NAN, 1.0f, 1000) == -1);
    assert(perception_fusion_sample(&pf, "vision_front", 1.0f, 2.0f, 1000) == -1);
    assert(pf.rejected_unknown == 1 && pf.rejected_nonfinite == 1 &&
           pf.rejected_range == 1);
    /* One source only: abstain (min_sources=2). */
    assert(perception_fusion_sample(&pf, "vision_front", 10.0f, 1.0f, 1000) == 0);
    assert(perception_fusion_fuse(&pf, 1100, &r) == 1);
    /* Out-of-order sample rejected, state preserved. */
    assert(perception_fusion_sample(&pf, "vision_front", 99.0f, 1.0f, 900) == -1);
    assert(pf.rejected_stale_order == 1);
    /* Two fresh agreeing sources fuse: weights 1.0 and 0.5. */
    assert(perception_fusion_sample(&pf, "lidar_top", 13.0f, 1.0f, 1000) == 0);
    assert(perception_fusion_fuse(&pf, 1100, &r) == 0);
    assert(r.sources_used == 2 && r.sources_stale == 0);
    assert(fabsf(r.value - 11.0f) < 0.001f);
    assert(r.disagreement > 1.4f && r.disagreement < 1.5f);
    /* Stale: abstain. */
    assert(perception_fusion_fuse(&pf, 2000, &r) == 1);
    /* Disagreement bound: tighten and abstain. */
    assert(perception_fusion_configure(&pf, 2, 0.5f, 0.1f) == 0);
    assert(perception_fusion_fuse(&pf, 1100, &r) == 1);
    assert(perception_fusion_configure(&pf, 0, 0.5f, 1.0f) == -1);

    /* Handler: exact sample msg only, remote refused. */
    perception_fusion_init(perception_fusion_module_state());
    assert(perception_fusion_add_channel(perception_fusion_module_state(),
                                         "gyro_z", 1.0f, 500) == 0);
    Message msg;
    memset(&msg, 0, sizeof(msg));
    PerceptionFusionSampleMsg sm;
    memset(&sm, 0, sizeof(sm));
    sm.magic = PERCEPTION_FUSION_SAMPLE_MAGIC;
    memcpy(sm.name, "gyro_z", sizeof("gyro_z"));
    sm.value = 1.0f; sm.confidence = 1.0f; sm.timestamp_ms = 100;
    memcpy(msg.data, &sm, sizeof(sm));
    msg.size = sizeof(sm); msg.type = MSG_NOTIFY;
    assert(perception_fusion_handle_message(&msg) == 0);
    msg.is_remote = 1;
    assert(perception_fusion_handle_message(&msg) == -1);
    msg.is_remote = 0; msg.type = MSG_REQUEST;
    assert(perception_fusion_handle_message(&msg) == -1);

    /* Action selection. */
    ActionSelectionState as;
    action_selection_init(&as);
    ActionSelectionCandidate cands[3];
    memset(cands, 0, sizeof(cands));
    memcpy(cands[0].name, "wait", sizeof("wait"));
    cands[0].expected_value = 0.2f; cands[0].risk = 0.0f; cands[0].cost = 0.0f;
    memcpy(cands[1].name, "move_forward", sizeof("move_forward"));
    cands[1].expected_value = 2.0f; cands[1].risk = 0.5f; cands[1].cost = 1.0f;
    memcpy(cands[2].name, "bad", sizeof("bad"));
    cands[2].expected_value = NAN; cands[2].risk = 0.0f;
    ActionSelectionDecision d;
    memset(&d, 0xA5, sizeof(d));
    /* No gates: abstain fail-closed even with a good candidate. */
    assert(action_selection_select(&as, cands, 3, &d) == 1);
    assert(as.abstained_no_gate == 1 && as.rejected_candidate == 1);
    /* Safety refuses. */
    assert(action_selection_set_gates(&as, refuse_gate, NULL, allow_gate, NULL) == 0);
    assert(action_selection_select(&as, cands, 3, &d) == 1);
    assert(as.abstained_safety == 1);
    /* Ethics refuses. */
    assert(action_selection_set_gates(&as, allow_gate, NULL, refuse_gate, NULL) == 0);
    assert(action_selection_select(&as, cands, 3, &d) == 1);
    assert(as.abstained_ethics == 1);
    /* Both allow: best score move_forward 2 - 0.5 - 0.1 = 1.4. */
    assert(action_selection_set_gates(&as, allow_gate, NULL, allow_gate, NULL) == 0);
    assert(action_selection_select(&as, cands, 3, &d) == 0);
    assert(strcmp(d.name, "move_forward") == 0);
    assert(fabsf(d.score - 1.4f) < 0.001f && d.candidate_index == 1);
    assert(as.selected == 1);
    /* Below floor / empty abstain. */
    assert(action_selection_configure(&as, 1.0f, 0.1f, 5.0f) == 0);
    assert(action_selection_select(&as, cands, 3, &d) == 1);
    assert(as.abstained_below_floor == 1);
    assert(action_selection_select(&as, NULL, 0, &d) == 1);
    assert(as.abstained_no_candidate == 1);
    assert(action_selection_select(&as, cands, 99, &d) == -1);

    /* Handler: module state has no gates by default -> refuse. */
    action_selection_init(action_selection_module_state());
    memset(&msg, 0, sizeof(msg));
    ActionSelectionCandidateMsg cm;
    memset(&cm, 0, sizeof(cm));
    cm.magic = ACTION_SELECTION_CANDIDATE_MAGIC;
    memcpy(cm.name, "move_forward", sizeof("move_forward"));
    cm.expected_value = 2.0f; cm.risk = 0.1f; cm.cost = 0.0f;
    memcpy(msg.data, &cm, sizeof(cm));
    msg.size = sizeof(cm); msg.type = MSG_REQUEST;
    assert(action_selection_handle_message(&msg) == -1);
    assert(action_selection_module_state()->abstained_no_gate == 1);
    assert(action_selection_set_gates(action_selection_module_state(),
                                      allow_gate, NULL, allow_gate, NULL) == 0);
    assert(action_selection_handle_message(&msg) == 0);

    printf("test_perception_fusion_action_selection: OK\n");
    return 0;
}
