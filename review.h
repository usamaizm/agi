#ifndef REVIEW_H
#define REVIEW_H

#include "module.h"

#define REVIEW_TEXT_MAX 160

typedef struct {
    int id;
    char target[REVIEW_TEXT_MAX];
    char finding[REVIEW_TEXT_MAX];
    int severity;
    int resolved;
} ReviewDescriptor;

typedef struct {
    ReviewDescriptor current;
    int initialized;
} ReviewState;

void review_init(void* state);
void review_run(void* state);
void review_cleanup(void* state);

void review_define(ReviewState* rs, int id, const char* target, const char* finding, int severity);
void review_set_resolved(ReviewState* rs, int resolved);
const ReviewDescriptor* review_descriptor(ReviewState* rs);

ReviewState* review_module_state(void);
Module* review_module(void);

#endif
