#include "tests.h"
#include "test.h"
#include "cognitive_tests.h"
#include "capabilities.h"
#include "context.h"
#include <string.h>
#include <stdio.h>

static TestsState state = {0};

void tests_init(void* state_ptr) {
    TestsState* t = (TestsState*)state_ptr;
    if (!t) return;
    memset(t, 0, sizeof(TestsState));
}

void tests_run(void* state_ptr) {
    TestsState* t = (TestsState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!t || !ctx) return;

    if (t->capability_test_count > 0) {
        float pass_rate = (float)t->passed / (t->passed + t->failed + 1);
        emit_action(ctx, ACTION_REWARD, pass_rate * 0.1f, 0);
    }
}

void tests_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int tests_capability_register(TestsState* t, const char* module_name, const char* capability) {
    if (!t || !module_name || !capability || t->capability_test_count >= TESTS_MAX_CAPABILITY_TESTS) return -1;
    CapabilityTestEntry* e = &t->capability_tests[t->capability_test_count++];
    strncpy(e->module_name, module_name, sizeof(e->module_name) - 1);
    e->module_name[sizeof(e->module_name) - 1] = '\0';
    strncpy(e->capability, capability, sizeof(e->capability) - 1);
    e->capability[sizeof(e->capability) - 1] = '\0';
    e->last_result = 0;
    e->run_count = 0;
    return t->capability_test_count - 1;
}

int tests_capability_record_result(TestsState* t, const char* capability, int passed) {
    if (!t || !capability) return -1;
    for (int i = 0; i < t->capability_test_count; i++) {
        if (strcmp(t->capability_tests[i].capability, capability) == 0) {
            t->capability_tests[i].last_result = passed ? 1 : 0;
            t->capability_tests[i].run_count++;
            if (passed) t->passed++; else t->failed++;
            return 0;
        }
    }
    return -1;
}

int tests_capability_score(TestsState* t) {
    if (!t) return 0;
    return t->passed - t->failed;
}

/* --- Capability suite ---------------------------------------------------
 * Exercises the capabilities module (backed by registry) and records
 * outcomes in the tracker above. TestFn convention: 0 = pass. */

static int test_capabilities_register_and_lookup(void) {
    CapabilitiesState c;
    memset(&c, 0, sizeof(c));
    capabilities_init(&c);

    if (capabilities_register(&c, "test_module", "test_capability", 2) < 0) return 1;
    if (!capabilities_has(&c, "test_capability")) return 2;
    const char* owner = capabilities_owner(&c, "test_capability");
    if (!owner || strcmp(owner, "test_module") != 0) return 3;
    if (capabilities_count(&c) != 1) return 4;
    return 0;
}

static int test_capabilities_enable_disable(void) {
    CapabilitiesState c;
    memset(&c, 0, sizeof(c));
    capabilities_init(&c);

    if (capabilities_register(&c, "test_module", "toggle_capability", 1) < 0) return 1;
    if (capabilities_set_enabled(&c, "toggle_capability", 0) != 0) return 2;
    if (capabilities_has(&c, "toggle_capability")) return 3;
    if (capabilities_set_enabled(&c, "toggle_capability", 1) != 0) return 4;
    if (!capabilities_has(&c, "toggle_capability")) return 5;
    if (capabilities_set_enabled(&c, "no_such_capability", 1) != -1) return 6;
    return 0;
}

static int test_capabilities_duplicate_and_tracker(void) {
    CapabilitiesState c;
    memset(&c, 0, sizeof(c));
    capabilities_init(&c);

    int first = capabilities_register(&c, "test_module", "dup_capability", 3);
    int second = capabilities_register(&c, "test_module", "dup_capability", 3);
    if (first < 0 || second != first) return 1;
    if (capabilities_count(&c) != 1) return 2;

    TestsState* t = tests_module_state();
    if (!t) return 3;
    if (tests_capability_register(t, "test_module", "dup_capability") < 0) return 4;
    if (tests_capability_record_result(t, "dup_capability", 1) != 0) return 5;
    if (tests_capability_score(t) < 1) return 6;
    return 0;
}

int tests_register_all(void) {
    TestsState* t = tests_module_state();
    if (!t) return -1;
    if (t->suites_registered) return 0;
    t->suites_registered = 1;

    if (cognitive_tests_register_all() != 0) return -1;

    TestState* ts = test_module_state();
    if (!ts) return -1;
    test_register(ts, "capabilities_register_and_lookup", test_capabilities_register_and_lookup);
    test_register(ts, "capabilities_enable_disable", test_capabilities_enable_disable);
    test_register(ts, "capabilities_duplicate_and_tracker", test_capabilities_duplicate_and_tracker);
    return 0;
}

TestsState* tests_module_state(void) {
    return &state;
}

Module* tests_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tests", &state, tests_init, tests_run, tests_cleanup);
    }
    return &m;
}
