#include "confusion.h"

#include <math.h>
#include <string.h>
#include <time.h>

static ConfusionState confusion_state = {0};

static int confusion_unit_or_unreported(float value) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= 1.0f);
}

static int confusion_state_valid(const ConfusionState* c) {
    return c && confusion_unit_or_unreported(c->confusion_level) &&
           confusion_unit_or_unreported(c->clarity_threshold) &&
           c->ambiguous_count >= 0 &&
           c->last_clarification >= 0 &&
           (c->need_input == 0 || c->need_input == 1) &&
           (c->need_input == 0 || c->confusion_level >= 0.0f);
}

void confusion_init(void* state) {
    ConfusionState* c = (ConfusionState*)state;
    if (!c) return;
    memset(c, 0, sizeof(*c));
    c->confusion_level = -1.0f;
    c->clarity_threshold = -1.0f;
}

float confusion_get_level(ConfusionState* c) {
    return c ? c->confusion_level : 0.0f;
}

void confusion_resolve(ConfusionState* c) {
    if (!confusion_state_valid(c) || c->confusion_level < 0.0f) return;
    c->confusion_level *= 0.5f;
    c->ambiguous_count = 0;
    c->need_input = 0;
    c->last_clarification = time(NULL);
}

void confusion_run(void* state) {
    /* No tick drift: confusion is producer-reported or
     * explicitly resolved, never derived by formula from
     * other modules' state. */
    (void)state;
}

void confusion_cleanup(void* state) {
    confusion_init(state);
}

int confusion_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ConfusionReportMsg)) {
        return -1;
    }
    ConfusionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!confusion_unit_or_unreported(payload.confusion_level) ||
        !confusion_unit_or_unreported(payload.clarity_threshold) ||
        payload.ambiguous_count < 0 ||
        (payload.need_input != 0 && payload.need_input != 1) ||
        (payload.need_input == 1 && payload.confusion_level < 0.0f) ||
        payload.last_clarification < 0 ||
        !confusion_state_valid(&confusion_state)) {
        return -1;
    }
    confusion_state.confusion_level = payload.confusion_level;
    confusion_state.clarity_threshold = payload.clarity_threshold;
    confusion_state.ambiguous_count = payload.ambiguous_count;
    confusion_state.need_input = payload.need_input;
    confusion_state.last_clarification =
        (time_t)payload.last_clarification;
    return 0;
}

ConfusionState* confusion_module_state(void) {
    return &confusion_state;
}

Module* confusion_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "confusion", &confusion_state,
                      confusion_init, confusion_run, confusion_cleanup);
    }
    return &m;
}
