#include "reviews.h"
#include <string.h>

static ReviewsState state = {0};

void reviews_init(void* state_ptr) {
    ReviewsState* rs = (ReviewsState*)state_ptr;
    if (!rs) return;
    memset(rs, 0, sizeof(ReviewsState));
    rs->next_id = 1;
}

void reviews_run(void* state_ptr) {
    ReviewsState* rs = (ReviewsState*)state_ptr;
    if (!rs) return;
    rs->unresolved_count = 0;
    for (int i = 0; i < rs->review_count; i++) {
        if (!rs->entries[i].resolved) rs->unresolved_count++;
    }
}

void reviews_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int reviews_add(ReviewsState* rs, const ReviewDescriptor* descriptor) {
    if (!rs || !descriptor || rs->review_count >= REVIEWS_MAX) return -1;
    ReviewDescriptor copy = *descriptor;
    if (copy.id <= 0) copy.id = rs->next_id++;
    rs->entries[rs->review_count] = copy;
    return rs->review_count++;
}

int reviews_set_resolved(ReviewsState* rs, int id, int resolved) {
    if (!rs || id <= 0) return -1;
    for (int i = 0; i < rs->review_count; i++) {
        if (rs->entries[i].id == id) {
            rs->entries[i].resolved = resolved ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int reviews_count(ReviewsState* rs) {
    return rs ? rs->review_count : 0;
}

ReviewsState* reviews_module_state(void) {
    return &state;
}

Module* reviews_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "reviews", &state, reviews_init, reviews_run, reviews_cleanup);
    }
    return &m;
}
