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

int reviews_add(ReviewsState* rs, const ReviewDescriptor* descriptor);
int reviews_set_resolved(ReviewsState* rs, int id, int resolved);
int reviews_count(ReviewsState* rs);

ReviewsState* reviews_module_state(void);
Module* reviews_module(void);

#endif
