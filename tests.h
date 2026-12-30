#ifndef TESTS_H
#define TESTS_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the live test-suite tracker. Every field
 * (suites_registered exactly 0/1, score = passed -
 * failed) must match current state exactly; a report
 * claiming different results rejects untouched. No
 * suite or result is ever accepted by message:
 * registering suites and recording results stay the
 * explicit tests_* paths, and nothing runs by message. */
typedef struct {
    int64_t capability_test_count;
    int64_t passed;
    int64_t failed;
    int64_t score;
    int32_t suites_registered;
} TestsReportMsg;

/* Real handler (dummy-handler tranche 43): MSG_NOTIFY
 * TestsReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define TESTS_CMD_MAGIC 0x54535431u
typedef enum { TESTS_CMD_REGISTER=1, TESTS_CMD_RECORD=2 } TestsCmdOp;
typedef struct { uint32_t magic; int32_t op; char module_name[32]; char capability[48]; int32_t passed; } TestsCmdMsg;
/* MSG_REQUEST command payload (handler tranche 1): typed, magic-checked,
 * fail-closed; invokes the real API, state untouched on reject.
 * MSG_NOTIFY report-sync above is retained as consistency check. */
int tests_handle_message(const Message* msg);

TestsState* tests_module_state(void);
Module* tests_module(void);

#endif
