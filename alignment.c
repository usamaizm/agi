#include "alignment.h"
#include "context.h"

void alignment_init(void* state) {
    AlignmentState* as = (AlignmentState*)state;
    as->alignment_count = 0;
    as->last_alignment = 0;
    as->max_alignment = 0;
}

void alignment_run(void* state) {
    AlignmentState* as = (AlignmentState*)state;
    if (!as) return;
    if (as->alignment_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void alignment_cleanup(void* state) {
    (void)state;
}

int alignment_get(AlignmentState* as) {
    return as ? as->last_alignment : 0;
}

void alignment_set(AlignmentState* as, int alignment) {
    if (!as || alignment <= 0) return;
    as->alignment_count++;
    as->last_alignment = alignment;
    if (alignment > as->max_alignment) {
        as->max_alignment = alignment;
    }
}

static AlignmentState state = {0};

AlignmentState* alignment_module_state(void) {
    return &state;
}

Module* alignment_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "alignment", &state, alignment_init, alignment_run, alignment_cleanup);
    }
    return &m;
}
