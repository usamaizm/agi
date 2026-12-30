#include "review.h"
#include "memory_safety.h"
#include <string.h>

static ReviewState state = {0};

static int review_padded_field(const char* field, size_t size,
                               int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int review_fits(const char* text, size_t size,
                       int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

void review_init(void* state_ptr) {
    ReviewState* rs = (ReviewState*)state_ptr;
    if (rs) memset(rs, 0, sizeof(*rs));
}

void review_run(void* state_ptr) {
    /* Ticking resolves nothing. */
    (void)state_ptr;
}

void review_cleanup(void* state_ptr) {
    ReviewState* rs = (ReviewState*)state_ptr;
    if (rs) memset(rs, 0, sizeof(*rs));
}

void review_define(ReviewState* rs, int id, const char* target,
                   const char* finding, int severity) {
    if (!rs || id <= 0 || severity < 0 ||
        !review_fits(target, sizeof(rs->current.target), 0) ||
        !review_fits(finding, sizeof(rs->current.finding), 1)) {
        return;
    }
    memset(&rs->current, 0, sizeof(rs->current));
    rs->current.id = id;
    safe_strcpy(rs->current.target, target, sizeof(rs->current.target));
    safe_strcpy(rs->current.finding, finding, sizeof(rs->current.finding));
    rs->current.severity = severity;
    rs->initialized = 1;
}

void review_set_resolved(ReviewState* rs, int resolved) {
    if (!rs || !rs->initialized ||
        (resolved != 0 && resolved != 1)) {
        return;
    }
    rs->current.resolved = resolved;
}

const ReviewDescriptor* review_descriptor(ReviewState* rs) {
    if (!rs || !rs->initialized) return NULL;
    return &rs->current;
}

int review_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReviewReportMsg)) {
        return -1;
    }
    ReviewReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.id <= 0 || payload.severity < 0 ||
        !review_padded_field(payload.target,
                             sizeof(payload.target), 0) ||
        !review_padded_field(payload.finding,
                             sizeof(payload.finding), 1) ||
        (payload.resolved != 0 && payload.resolved != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    state.current.id = payload.id;
    safe_strcpy(state.current.target, payload.target, sizeof(state.current.target));
    safe_strcpy(state.current.finding, payload.finding, sizeof(state.current.finding));
    state.current.severity = payload.severity;
    state.current.resolved = payload.resolved;
    state.initialized = 1;
    return 0;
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
