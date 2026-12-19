#ifndef REVIEWS_H
#define REVIEWS_H

#include "review.h"

#define REVIEWS_MAX 256

typedef struct {
    ReviewDescriptor entries[REVIEWS_MAX];
    int review_count;
    int unresolved_count;
    int next_id;
} ReviewsState;

void reviews_init(void* state);
void reviews_run(void* state);
void reviews_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * id, and a full table reject (-1) instead of inventing
 * an id or silently replacing an entry;
 * unresolved_count is exact on append and next_id stays
 * ahead of every recorded id. */
int reviews_add(ReviewsState* rs, const ReviewDescriptor* descriptor);
/* Exactly 0/1 on a recorded review; an unknown id or a
 * non-0/1 flag rejects (-1), never coerced, and
 * unresolved_count stays exact. */
int reviews_set_resolved(ReviewsState* rs, int id, int resolved);
int reviews_count(ReviewsState* rs);

/* Real handler (dummy-handler tranche 24): MSG_NOTIFY
 * ReviewReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int reviews_handle_message(const Message* msg);

ReviewsState* reviews_module_state(void);
Module* reviews_module(void);

#endif
