#include "tests.h"
#include "test.h"
#include "cognitive_tests.h"
#include "capabilities.h"
#include <string.h>
#include <stdio.h>

static TestsState state = {0};

void tests_init(void* state_ptr) {
    TestsState* t = (TestsState*)state_ptr;
    if (!t) return;
    memset(t, 0, sizeof(TestsState));
}

void tests_run(void* state_ptr) {
    (void)state_ptr;
}

void tests_cleanup(void* state_ptr) {
    tests_init(state_ptr);
}

int tests_capability_register(TestsState* t, const char* module_name, const char* capability) {
    if (!t || !module_name || !capability ||
        !module_name[0] || !capability[0] ||
        strlen(module_name) >= sizeof(t->capability_tests[0].module_name) ||
        strlen(capability) >= sizeof(t->capability_tests[0].capability) ||
        t->capability_test_count < 0 ||
        t->capability_test_count >= TESTS_MAX_CAPABILITY_TESTS) return -1;
    for (int i = 0; i < t->capability_test_count; i++) {
        if (strcmp(t->capability_tests[i].capability,
                   capability) == 0) {
            /* Exact re-registration is idempotent (the
             * capability suite re-runs in one process); the
             * same capability under another module would
             * shadow the first entry, so it rejects. */
            return strcmp(t->capability_tests[i].module_name,
                          module_name) == 0 ? i : -1;
        }
    }
    CapabilityTestEntry* e = &t->capability_tests[t->capability_test_count++];
    memset(e, 0, sizeof(*e));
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

    if (cognitive_tests_register_all() != 0) return -1;

    TestState* ts = test_module_state();
    if (!ts) return -1;
    if (test_register(ts, "capabilities_register_and_lookup",
                      test_capabilities_register_and_lookup) < 0 ||
        test_register(ts, "capabilities_enable_disable",
                      test_capabilities_enable_disable) < 0 ||
        test_register(ts, "capabilities_duplicate_and_tracker",
                      test_capabilities_duplicate_and_tracker) < 0) {
        return -1;
    }
    /* Only claim registration once every suite is in: a
     * failed attempt must stay retryable, not read as
     * registered on the next call. */
    t->suites_registered = 1;
    return 0;
}

int tests_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST && msg->size == sizeof(TestsCmdMsg)) {
        TestsCmdMsg p; memcpy(&p, msg->data, sizeof(p));
        if (p.magic != TESTS_CMD_MAGIC) return -1;
    if (p.op==TESTS_CMD_REGISTER) {
        if (!memchr(p.module_name,0,sizeof p.module_name)||!memchr(p.capability,0,sizeof p.capability)) return -1;
        return tests_capability_register(&state,p.module_name,p.capability)>=0?0:-1;
    }
    if (p.op==TESTS_CMD_RECORD) {
        if (!memchr(p.capability,0,sizeof p.capability)||(p.passed!=0&&p.passed!=1)) return -1;
        return tests_capability_record_result(&state,p.capability,p.passed);
    }
    return -1;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TestsReportMsg)) {
        return -1;
    }
    TestsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (state.capability_test_count < 0 ||
        state.capability_test_count >
            TESTS_MAX_CAPABILITY_TESTS ||
        state.passed < 0 || state.failed < 0 ||
        (payload.suites_registered != 0 &&
         payload.suites_registered != 1)) {
        return -1;
    }
    if (payload.capability_test_count !=
            (int64_t)state.capability_test_count ||
        payload.passed != (int64_t)state.passed ||
        payload.failed != (int64_t)state.failed ||
        payload.score !=
            (int64_t)state.passed - (int64_t)state.failed ||
        payload.suites_registered !=
            (state.suites_registered ? 1 : 0)) {
        return -1;
    }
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
