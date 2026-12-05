#ifndef CAPABILITY_TEST_H
#define CAPABILITY_TEST_H

#include "module.h"

#define CAPABILITY_TEST_MAX_TESTS 64

typedef struct {
    char capability[48];
    char module_name[32];
    int last_result;
    int run_count;
} CapabilityTestEntry;

typedef struct {
    CapabilityTestEntry tests[CAPABILITY_TEST_MAX_TESTS];
    int test_count;
    int passed;
    int failed;
} CapabilityTestState;

void capability_test_init(void* state);
void capability_test_run(void* state);
void capability_test_cleanup(void* state);

int capability_test_register(CapabilityTestState* ct, const char* module_name, const char* capability);
int capability_test_record_result(CapabilityTestState* ct, const char* capability, int passed);
int capability_test_score(CapabilityTestState* ct);

CapabilityTestState* capability_test_module_state(void);
Module* capability_test_module(void);

#endif
