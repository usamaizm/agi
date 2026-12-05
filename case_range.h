#ifndef CASE_RANGE_H
#define CASE_RANGE_H

#include "module.h"

typedef struct {
    int total_calls;
    int range_a_hits;
    int range_b_hits;
    int range_c_hits;
    int last_input;
    char last_category[16];
} CaseRangeState;

void case_range_init(void* state);
void case_range_run(void* state);
void case_range_cleanup(void* state);

const char* case_range_classify(CaseRangeState* crs, int value);

CaseRangeState* case_range_module_state(void);
Module* case_range_module(void);

#endif
