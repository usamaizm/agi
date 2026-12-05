#include "review.h"
#include "module.h"
#include "context.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static ReviewState state = {0};

void review_init(void* state_ptr) {
    ReviewState* rs = (ReviewState*)state_ptr;
    if (!rs) return;
    memset(rs, 0, sizeof(ReviewState));
    printf("[Review] Module initialized\n");
}

void review_run(void* state_ptr) {
    ReviewState* rs = (ReviewState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!rs || !ctx) return;

    if (rs->initialized) {
        if (rs->current.resolved) {
            emit_action(ctx, ACTION_REWARD, 0.1f, 0);
        } else if (rs->current.severity > 5) {
            emit_action(ctx, ACTION_PENALTY, 0.05f * rs->current.severity * 0.1f, 0);
        }
    }
}

void review_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void review_define(ReviewState* rs, int id, const char* target, const char* finding, int severity) {
    if (!rs || !target || !finding) return;
    rs->current.id = id;
    strncpy(rs->current.target, target, sizeof(rs->current.target) - 1);
    rs->current.target[sizeof(rs->current.target) - 1] = '\0';
    strncpy(rs->current.finding, finding, sizeof(rs->current.finding) - 1);
    rs->current.finding[sizeof(rs->current.finding) - 1] = '\0';
    rs->current.severity = severity;
    rs->initialized = 1;
}

void review_set_resolved(ReviewState* rs, int resolved) {
    if (!rs) return;
    rs->current.resolved = resolved ? 1 : 0;
}

const ReviewDescriptor* review_descriptor(ReviewState* rs) {
    if (!rs || !rs->initialized) return NULL;
    return &rs->current;
}

ReviewState* review_module_state(void) {
    return &state;
}

Module* review_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "review", &state, review_init, review_run, review_cleanup);
    }
    return &m;
}
