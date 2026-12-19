/* Dummy-handler tranche 5: mind-cluster handlers (awareness,
 * attention, reasoning, consciousness, self_awareness, brain).
 * Pins each handler's contract: accepted signal mutates exactly
 * the documented state; unknown type, malformed payload, and
 * full-table cases are rejected (-1) with state untouched —
 * fail-closed, never absorbed. Handlers record and report; they
 * never fabricate mind: no *_run tick and no message moves
 * alertness, attention span, consciousness level/metacognition,
 * self-awareness level/introspection depth, or brain processing
 * power, and a recorded hypothesis stays unverified. */

#include "awareness.h"
#include "attention.h"
#include "reasoning.h"
#include "consciousness.h"
#include "self_awareness.h"
#include "brain.h"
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
    /* awareness: sense recorded; alertness never drifts, focus is
     * the plain average of recorded readings. */
    awareness_init(awareness_module_state());
    float alertness = awareness_module_state()->alertness;
    AwarenessSenseMsg sense = {0};
    sense.modality = 1;
    sense.value = 0.8f;
    Message m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == 0);
    sense.value = 0.4f;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == 0);
    assert(awareness_module_state()->sense_count == 2);
    for (int i = 0; i < 200; i++)
        awareness_run(awareness_module_state());
    assert(awareness_module_state()->alertness == alertness);
    assert(fabsf(awareness_module_state()->focus[1] - 0.6f) < 1e-6f);
    assert(awareness_module_state()->focus[0] == 0.0f);
    m = binary_msg(MSG_REQUEST, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == -1);
    sense.modality = 4;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == -1);
    sense.modality = -1;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == -1);
    sense.modality = 0;
    sense.value = NAN;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == -1);
    sense.value = 1.5f;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense) - 1);
    assert(awareness_handle_message(&m) == -1);
    assert(awareness_module_state()->sense_count == 2);
    /* Full sense table rejects instead of evicting. */
    sense.value = 0.5f;
    for (int i = 2; i < 32; i++) {
        m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
        assert(awareness_handle_message(&m) == 0);
    }
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(awareness_handle_message(&m) == -1);
    assert(awareness_module_state()->sense_count == 32);

    /* attention: explicit focus recorded; span/focus_count never
     * drift by ticking. */
    attention_init(attention_module_state());
    AttentionFocusMsg focus = {0};
    strcpy(focus.target, "the task");
    focus.priority = 0.9f;
    m = binary_msg(MSG_NOTIFY, &focus, sizeof(focus));
    assert(attention_handle_message(&m) == 0);
    assert(attention_module_state()->item_count == 1);
    assert(attention_module_state()->current_focus == 0);
    float span = attention_module_state()->current_attention_span;
    int focus_count = attention_module_state()->items[0].focus_count;
    for (int i = 0; i < 200; i++)
        attention_run(attention_module_state());
    assert(attention_module_state()->current_attention_span == span);
    assert(attention_module_state()->items[0].focus_count ==
           focus_count);
    m = binary_msg(MSG_REQUEST, &focus, sizeof(focus));
    assert(attention_handle_message(&m) == -1);
    focus.priority = NAN;
    m = binary_msg(MSG_NOTIFY, &focus, sizeof(focus));
    assert(attention_handle_message(&m) == -1);
    focus.priority = 2.0f;
    m = binary_msg(MSG_NOTIFY, &focus, sizeof(focus));
    assert(attention_handle_message(&m) == -1);
    focus.priority = 0.5f;
    focus.target[10] = 'x'; /* nonzero padding past the NUL */
    m = binary_msg(MSG_NOTIFY, &focus, sizeof(focus));
    assert(attention_handle_message(&m) == -1);
    assert(attention_module_state()->item_count == 1);
    /* Full item table rejects a new target; known target updates. */
    for (int i = 1; i < MAX_ATTENTION_ITEMS; i++) {
        AttentionFocusMsg item = {0};
        snprintf(item.target, sizeof(item.target), "item-%d", i);
        item.priority = 0.5f;
        m = binary_msg(MSG_NOTIFY, &item, sizeof(item));
        assert(attention_handle_message(&m) == 0);
    }
    AttentionFocusMsg extra = {0};
    strcpy(extra.target, "one too many");
    extra.priority = 0.5f;
    m = binary_msg(MSG_NOTIFY, &extra, sizeof(extra));
    assert(attention_handle_message(&m) == -1);
    assert(attention_module_state()->item_count ==
           MAX_ATTENTION_ITEMS);
    AttentionFocusMsg known = {0};
    strcpy(known.target, "the task");
    known.priority = 0.7f;
    m = binary_msg(MSG_NOTIFY, &known, sizeof(known));
    assert(attention_handle_message(&m) == 0);

    /* reasoning: hypothesis recorded unverified; nothing verified
     * or promoted by message; full table rejects (no eviction). */
    reasoning_init(reasoning_module_state());
    ReasoningHypothesisMsg hyp = {0};
    strcpy(hyp.claim, "the bridge holds");
    hyp.confidence = 0.6f;
    m = binary_msg(MSG_NOTIFY, &hyp, sizeof(hyp));
    assert(reasoning_handle_message(&m) == 0);
    assert(reasoning_module_state()->hypothesis_count == 1);
    assert(reasoning_module_state()->hypotheses[0].verified == 0);
    assert(reasoning_module_state()->hypotheses[0].confidence ==
           0.6f);
    m = binary_msg(MSG_REQUEST, &hyp, sizeof(hyp));
    assert(reasoning_handle_message(&m) == -1);
    hyp.confidence = INFINITY;
    m = binary_msg(MSG_NOTIFY, &hyp, sizeof(hyp));
    assert(reasoning_handle_message(&m) == -1);
    hyp.confidence = -0.1f;
    m = binary_msg(MSG_NOTIFY, &hyp, sizeof(hyp));
    assert(reasoning_handle_message(&m) == -1);
    hyp.confidence = 0.5f;
    hyp.claim[20] = 'x'; /* nonzero padding past the NUL */
    m = binary_msg(MSG_NOTIFY, &hyp, sizeof(hyp));
    assert(reasoning_handle_message(&m) == -1);
    assert(reasoning_module_state()->hypothesis_count == 1);
    for (int i = 1; i < MAX_HYPOTHESES; i++) {
        ReasoningHypothesisMsg item = {0};
        snprintf(item.claim, sizeof(item.claim), "claim-%d", i);
        item.confidence = 0.5f;
        m = binary_msg(MSG_NOTIFY, &item, sizeof(item));
        assert(reasoning_handle_message(&m) == 0);
    }
    ReasoningHypothesisMsg extra_hyp = {0};
    strcpy(extra_hyp.claim, "one too many");
    extra_hyp.confidence = 0.5f;
    m = binary_msg(MSG_NOTIFY, &extra_hyp, sizeof(extra_hyp));
    assert(reasoning_handle_message(&m) == -1);
    assert(reasoning_module_state()->hypothesis_count ==
           MAX_HYPOTHESES);
    assert(strcmp(reasoning_module_state()->hypotheses[0].claim,
                  "the bridge holds") == 0);

    /* consciousness: stimulus noticed; level/metacognition/
     * self-reflection never drift or inflate. */
    consciousness_init(consciousness_module_state());
    int level = consciousness_module_state()->level;
    float metacognition =
        consciousness_module_state()->metacognition;
    float self_reflection =
        consciousness_module_state()->self_reflection;
    int focus_before = consciousness_module_state()->focus_index;
    m = text_msg(MSG_NOTIFY, "a sound");
    assert(consciousness_handle_message(&m) == 0);
    assert(consciousness_module_state()->focus_index ==
           focus_before + 1);
    /* Known stimulus refreshes without growing the table. */
    m = text_msg(MSG_NOTIFY, "a sound");
    assert(consciousness_handle_message(&m) == 0);
    assert(consciousness_module_state()->focus_index ==
           focus_before + 1);
    for (int i = 0; i < 200; i++)
        consciousness_run(consciousness_module_state());
    consciousness_reflect(consciousness_module_state(),
                          "I think about myself");
    assert(consciousness_module_state()->level == level);
    assert(consciousness_module_state()->metacognition ==
           metacognition);
    assert(consciousness_module_state()->self_reflection ==
           self_reflection);
    m = text_msg(MSG_REQUEST, "a sound");
    assert(consciousness_handle_message(&m) == -1);
    m = text_msg(MSG_NOTIFY, "");
    assert(consciousness_handle_message(&m) == -1);
    /* Unterminated text rejects. */
    Message raw;
    memset(&raw, 0, sizeof(raw));
    raw.type = MSG_NOTIFY;
    raw.from_port = -1;
    raw.size = 4;
    memcpy(raw.data, "abcd", 4);
    assert(consciousness_handle_message(&raw) == -1);
    /* Fill to capacity (notice cap is MAX_AWARENESS - 1 entries);
     * a new stimulus then rejects, a known one still refreshes. */
    while (consciousness_module_state()->focus_index <
           MAX_AWARENESS - 1) {
        char stimulus[32];
        snprintf(stimulus, sizeof(stimulus), "stimulus-%d",
                 consciousness_module_state()->focus_index);
        m = text_msg(MSG_NOTIFY, stimulus);
        assert(consciousness_handle_message(&m) == 0);
    }
    m = text_msg(MSG_NOTIFY, "one too many");
    assert(consciousness_handle_message(&m) == -1);
    m = text_msg(MSG_NOTIFY, "a sound");
    assert(consciousness_handle_message(&m) == 0);

    /* self_awareness: description recorded; level/depth never
     * drift or inflate. */
    self_awareness_init(self_awareness_module_state());
    float sa_level =
        self_awareness_module_state()->self_awareness_level;
    float depth =
        self_awareness_module_state()->introspection_depth;
    m = text_msg(MSG_NOTIFY, "focused on the task");
    assert(self_awareness_handle_message(&m) == 0);
    assert(self_awareness_module_state()->history_count == 1);
    assert(strcmp(self_awareness_module_state()->history[0]
                      .description,
                  "focused on the task") == 0);
    for (int i = 0; i < 200; i++)
        self_awareness_run(self_awareness_module_state());
    assert(self_awareness_module_state()->self_awareness_level ==
           sa_level);
    assert(self_awareness_module_state()->introspection_depth ==
           depth);
    assert(self_awareness_module_state()->history_count == 1);
    m = text_msg(MSG_REQUEST, "focused on the task");
    assert(self_awareness_handle_message(&m) == -1);
    m = text_msg(MSG_NOTIFY, "");
    assert(self_awareness_handle_message(&m) == -1);
    memset(&raw, 0, sizeof(raw));
    raw.type = MSG_NOTIFY;
    raw.from_port = -1;
    raw.size = 4;
    memcpy(raw.data, "abcd", 4);
    assert(self_awareness_handle_message(&raw) == -1);
    assert(self_awareness_module_state()->history_count == 1);
    while (self_awareness_module_state()->history_count <
           MAX_METACOGNITIVE_STATES) {
        char description[32];
        snprintf(description, sizeof(description), "state-%d",
                 self_awareness_module_state()->history_count);
        m = text_msg(MSG_NOTIFY, description);
        assert(self_awareness_handle_message(&m) == 0);
    }
    m = text_msg(MSG_NOTIFY, "one too many");
    assert(self_awareness_handle_message(&m) == -1);
    assert(self_awareness_module_state()->history_count ==
           MAX_METACOGNITIVE_STATES);

    /* brain: named region activates; unknown region rejects;
     * activity/processing power never drift by ticking. */
    brain_init(brain_module_state());
    float processing = brain_module_state()->processing_power;
    m = text_msg(MSG_NOTIFY, "cognition");
    assert(brain_handle_message(&m) == 0);
    int cognition_index = -1;
    for (int i = 0; i < brain_module_state()->region_count; i++) {
        if (strcmp(brain_module_state()->regions[i].name,
                   "cognition") == 0) {
            cognition_index = i;
        }
    }
    assert(cognition_index >= 0);
    assert(brain_module_state()->regions[cognition_index].activity ==
           1.0f);
    float activities[MAX_BRAIN_REGIONS];
    for (int i = 0; i < MAX_BRAIN_REGIONS; i++) {
        activities[i] = brain_module_state()->regions[i].activity;
    }
    for (int i = 0; i < 200; i++) brain_run(brain_module_state());
    for (int i = 0; i < MAX_BRAIN_REGIONS; i++) {
        assert(brain_module_state()->regions[i].activity ==
               activities[i]);
    }
    assert(brain_module_state()->processing_power == processing);
    m = text_msg(MSG_NOTIFY, "no such region");
    assert(brain_handle_message(&m) == -1);
    m = text_msg(MSG_REQUEST, "cognition");
    assert(brain_handle_message(&m) == -1);
    m = text_msg(MSG_NOTIFY, "");
    assert(brain_handle_message(&m) == -1);
    memset(&raw, 0, sizeof(raw));
    raw.type = MSG_NOTIFY;
    raw.from_port = -1;
    raw.size = 4;
    memcpy(raw.data, "abcd", 4);
    assert(brain_handle_message(&raw) == -1);

    printf("test_mind_handlers: all assertions passed\n");
    return 0;
}
