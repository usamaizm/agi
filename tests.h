#ifndef TESTS_H
#define TESTS_H

#include "module.h"

/*
 * tests — the test-suite collection.
 *
 * test (test.h) is the harness: register/run/report. tests is the
 * collection of suites that register into that harness:
 * tests_register_all() registers every suite — currently the cognitive
 * suite (cognitive_tests.c) and the capability suite (below, folded in
 * from the former capability_test module, 2026-12-05 checkup).
 *
 * The capability-test tracker from capability_test lives here too:
 * tests_capability_register / _record_result / _score track per-
 * capability test outcomes; the capability suite exercises the
 * capabilities module and records its results in the tracker.
 */

#define TESTS_MAX_CAPABILITY_TESTS 64

typedef struct {
    char capability[48];
    char module_name[32];
    int last_result;
    int run_count;
} CapabilityTestEntry;

typedef struct {
    CapabilityTestEntry capability_tests[TESTS_MAX_CAPABILITY_TESTS];
    int capability_test_count;
    int passed;
    int failed;
    int suites_registered;
} TestsState;

void tests_init(void* state);
void tests_run(void* state);
void tests_cleanup(void* state);

/* Register every suite with the test harness. Idempotent. */
int tests_register_all(void);

int tests_capability_register(TestsState* t, const char* module_name, const char* capability);
int tests_capability_record_result(TestsState* t, const char* capability, int passed);
int tests_capability_score(TestsState* t);

TestsState* tests_module_state(void);
Module* tests_module(void);

#endif
