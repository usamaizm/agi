#ifndef MUST_CHECK_H
#define MUST_CHECK_H

#include "module.h"

#ifdef __GNUC__
#define MUST_CHECK __attribute__((warn_unused_result))
#define NO_IGNORE __attribute__((warn_unused_result))
#else
#define MUST_CHECK
#define NO_IGNORE
#endif

typedef struct {
    int calls_made;
    int results_used;
    int results_ignored;
    int last_result;
} MustCheckState;

void must_check_init(void* state);
void must_check_run(void* state);
void must_check_cleanup(void* state);

MUST_CHECK int must_check_compute(int a, int b);
MUST_CHECK int must_check_validate(const char* input);
MUST_CHECK int must_check_allocate(int size);

int must_check_used_count(MustCheckState* ms);
int must_check_ignored_count(MustCheckState* ms);

MustCheckState* must_check_module_state(void);
Module* must_check_module(void);

#endif
