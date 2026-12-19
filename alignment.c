#include "alignment.h"
#include <limits.h>
#include <string.h>

static AlignmentState alignment_state = {0};

static int alignment_is_power_of_two(int value) {
    return value > 0 && (value & (value - 1)) == 0;
}

static int alignment_report_valid(const AlignmentReportMsg* m) {
    if (m->alignment_count < 0) return 0;
    if (m->alignment_count == 0) {
        return m->last_alignment == 0 &&
               m->max_alignment == 0;
    }
    return alignment_is_power_of_two(m->last_alignment) &&
           alignment_is_power_of_two(m->max_alignment) &&
           m->max_alignment >= m->last_alignment;
}

void alignment_init(void* state) {
    if (state) memset(state, 0, sizeof(AlignmentState));
}

void alignment_run(void* state) {
    /* Ticking aligns nothing. */
    (void)state;
}

void alignment_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(AlignmentState));
}

int alignment_get(AlignmentState* as) {
    return as ? as->last_alignment : 0;
}

void alignment_set(AlignmentState* as, int alignment) {
    if (!as || !alignment_is_power_of_two(alignment) ||
        as->alignment_count < 0 ||
        as->alignment_count >= INT_MAX) {
        return;
    }
    as->alignment_count++;
    as->last_alignment = alignment;
    if (alignment > as->max_alignment) {
        as->max_alignment = alignment;
    }
}

int alignment_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AlignmentReportMsg)) {
        return -1;
    }
    AlignmentReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!alignment_report_valid(&payload)) return -1;
    memset(&alignment_state, 0, sizeof(alignment_state));
    alignment_state.alignment_count = payload.alignment_count;
    alignment_state.last_alignment = payload.last_alignment;
    alignment_state.max_alignment = payload.max_alignment;
    return 0;
}

AlignmentState* alignment_module_state(void) {
    return &alignment_state;
}

Module* alignment_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "alignment", &alignment_state,
                      alignment_init, alignment_run,
                      alignment_cleanup);
    }
    return &m;
}
