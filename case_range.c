#include "case_range.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static CaseRangeState state = {0};

static const char* case_range_category(int value) {
    if (value >= 0 && value <= 9) return "digit";
    if (value >= 10 && value <= 19) return "teens";
    if (value >= 20 && value <= 100) return "score";
    return "other";
}

static int case_range_padded_category(const char* field,
                                      size_t size,
                                      int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static void case_range_bump(int* count) {
    if (*count >= 0 && *count < INT_MAX) (*count)++;
}

void case_range_init(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(CaseRangeState));
}

const char* case_range_classify(CaseRangeState* crs, int value) {
    if (!crs) return "error";
    const char* cat = case_range_category(value);
    case_range_bump(&crs->total_calls);
    if (value >= 0 && value <= 9) {
        case_range_bump(&crs->range_a_hits);
    } else if (value >= 10 && value <= 19) {
        case_range_bump(&crs->range_b_hits);
    } else if (value >= 20 && value <= 100) {
        case_range_bump(&crs->range_c_hits);
    }
    crs->last_input = value;
    memset(crs->last_category, 0, sizeof(crs->last_category));
    safe_strcpy(crs->last_category, cat, sizeof(crs->last_category));
    return cat;
}

void case_range_run(void* state_ptr) {
    /* Ticking classifies nothing. */
    (void)state_ptr;
}

void case_range_cleanup(void* state_ptr) {
    case_range_init(state_ptr);
}

int case_range_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CaseRangeReportMsg)) {
        return -1;
    }
    CaseRangeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.total_calls < 0 || payload.range_a_hits < 0 ||
        payload.range_b_hits < 0 || payload.range_c_hits < 0 ||
        payload.range_a_hits > payload.total_calls ||
        payload.range_b_hits >
            payload.total_calls - payload.range_a_hits ||
        payload.range_c_hits > payload.total_calls -
                                   payload.range_a_hits -
                                   payload.range_b_hits ||
        !case_range_padded_category(
            payload.last_category, sizeof(payload.last_category),
            payload.total_calls == 0)) {
        return -1;
    }
    if (payload.total_calls == 0) {
        if (payload.last_input != 0 ||
            payload.last_category[0] != '\0') {
            return -1;
        }
    } else {
        if (strcmp(payload.last_category,
                   case_range_category(payload.last_input)) != 0 ||
            (payload.last_input >= 0 && payload.last_input <= 9 &&
             payload.range_a_hits == 0) ||
            (payload.last_input >= 10 &&
             payload.last_input <= 19 &&
             payload.range_b_hits == 0) ||
            (payload.last_input >= 20 &&
             payload.last_input <= 100 &&
             payload.range_c_hits == 0)) {
            return -1;
        }
    }
    memset(&state, 0, sizeof(state));
    state.total_calls = payload.total_calls;
    state.range_a_hits = payload.range_a_hits;
    state.range_b_hits = payload.range_b_hits;
    state.range_c_hits = payload.range_c_hits;
    state.last_input = payload.last_input;
    memcpy(state.last_category, payload.last_category,
           sizeof(state.last_category));
    return 0;
}

CaseRangeState* case_range_module_state(void) {
    return &state;
}

Module* case_range_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "case_range", &state,
                      case_range_init, case_range_run,
                      case_range_cleanup);
    }
    return &m;
}
