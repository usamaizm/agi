#include "case_range.h"
#include <stdio.h>
#include <string.h>

void case_range_init(void* state) {
    CaseRangeState* crs = (CaseRangeState*)state;
    crs->total_calls = 0;
    crs->range_a_hits = 0;
    crs->range_b_hits = 0;
    crs->range_c_hits = 0;
    crs->last_input = 0;
    crs->last_category[0] = '\0';
}

const char* case_range_classify(CaseRangeState* crs, int value) {
    if (!crs) return "error";
    crs->total_calls++;
    crs->last_input = value;

    const char* cat;
    if (value >= 0 && value <= 9) {
        cat = "digit";
        crs->range_a_hits++;
    } else if (value >= 10 && value <= 19) {
        cat = "teens";
        crs->range_b_hits++;
    } else if (value >= 20 && value <= 100) {
        cat = "score";
        crs->range_c_hits++;
    } else {
        cat = "other";
    }

    strncpy(crs->last_category, cat, sizeof(crs->last_category) - 1);
    crs->last_category[sizeof(crs->last_category) - 1] = '\0';
    return cat;
}

void case_range_run(void* state) {
    CaseRangeState* crs = (CaseRangeState*)state;

    printf("[case_range] 0-9:   %d → %s\n", 5,  case_range_classify(crs, 5));
    printf("[case_range] 10-19: %d → %s\n", 15, case_range_classify(crs, 15));
    printf("[case_range] 20-100: %d → %s\n", 42, case_range_classify(crs, 42));
    printf("[case_range] 101+:  %d → %s\n", 200, case_range_classify(crs, 200));

    printf("[case_range] hits: digit=%d teens=%d score=%d\n",
           crs->range_a_hits, crs->range_b_hits, crs->range_c_hits);
}

void case_range_cleanup(void* state) {
    (void)state;
}

static CaseRangeState state = {0};

CaseRangeState* case_range_module_state(void) {
    return &state;
}

Module* case_range_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "case_range", &state,
                      case_range_init, case_range_run, case_range_cleanup);
    }
    return &m;
}
