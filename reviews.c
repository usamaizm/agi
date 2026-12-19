#include "reviews.h"
#include <limits.h>
#include <string.h>

static ReviewsState state = {0};

static int reviews_field(const char* field, size_t size,
                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int reviews_valid(const ReviewDescriptor* d) {
    /* INT_MAX rejects so next_id can stay ahead of every
     * recorded id without wrapping. */
    return d && d->id > 0 && d->id < INT_MAX &&
           reviews_field(d->target, sizeof(d->target), 0) &&
           reviews_field(d->finding, sizeof(d->finding), 1) &&
           d->severity >= 0 &&
           (d->resolved == 0 || d->resolved == 1);
}

static int reviews_count_valid(const ReviewsState* rs) {
    return rs->review_count >= 0 &&
           rs->review_count <= REVIEWS_MAX;
}

static void reviews_recount(ReviewsState* rs) {
    rs->unresolved_count = 0;
    for (int i = 0; i < rs->review_count; i++) {
        if (!rs->entries[i].resolved) rs->unresolved_count++;
    }
}

void reviews_init(void* state_ptr) {
    ReviewsState* rs = (ReviewsState*)state_ptr;
    if (rs) {
        memset(rs, 0, sizeof(*rs));
        rs->next_id = 1;
    }
}

void reviews_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and resolves
     * nothing. */
    ReviewsState* rs = (ReviewsState*)state_ptr;
    if (rs && reviews_count_valid(rs)) reviews_recount(rs);
}

void reviews_cleanup(void* state_ptr) {
    ReviewsState* rs = (ReviewsState*)state_ptr;
    if (rs) memset(rs, 0, sizeof(*rs));
}

int reviews_add(ReviewsState* rs, const ReviewDescriptor* descriptor) {
    if (!rs || !reviews_valid(descriptor) ||
        !reviews_count_valid(rs) ||
        rs->review_count >= REVIEWS_MAX) {
        return -1;
    }
    for (int i = 0; i < rs->review_count; i++) {
        if (rs->entries[i].id == descriptor->id) return -1;
    }
    rs->entries[rs->review_count] = *descriptor;
    if (descriptor->id >= rs->next_id) {
        rs->next_id = descriptor->id + 1;
    }
    rs->review_count++;
    reviews_recount(rs);
    return rs->review_count - 1;
}

int reviews_set_resolved(ReviewsState* rs, int id, int resolved) {
    if (!rs || id <= 0 || !reviews_count_valid(rs) ||
        (resolved != 0 && resolved != 1)) {
        return -1;
    }
    for (int i = 0; i < rs->review_count; i++) {
        if (rs->entries[i].id == id) {
            rs->entries[i].resolved = resolved;
            reviews_recount(rs);
            return 0;
        }
    }
    return -1;
}

int reviews_count(ReviewsState* rs) {
    return rs && reviews_count_valid(rs) ? rs->review_count : 0;
}

int reviews_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReviewReportMsg)) {
        return -1;
    }
    ReviewReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ReviewDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.id = payload.id;
    memcpy(descriptor.target, payload.target, sizeof(payload.target));
    memcpy(descriptor.finding, payload.finding,
           sizeof(payload.finding));
    descriptor.severity = payload.severity;
    descriptor.resolved = payload.resolved;
    return reviews_add(&state, &descriptor) < 0 ? -1 : 0;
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
