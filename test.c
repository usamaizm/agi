#include "test.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void test_init(void* state) {
    TestState* ts = (TestState*)state;
    ts->test_count = 0;
    ts->passed = 0;
    ts->failed = 0;
    ts->skipped = 0;
    ts->current_suite[0] = '\0';
}

void test_run(void* state) {
    TestState* ts = (TestState*)state;
    test_run_all(ts);
}

void test_cleanup(void* state) {
    (void)state;
}

int test_register(TestState* ts, const char* name, TestFn fn) {
    if (!ts || !name || !fn || ts->test_count >= MAX_TESTS) return -1;

    TestEntry* e = &ts->tests[ts->test_count++];
    strncpy(e->name, name, MAX_TEST_NAME - 1);
    e->name[MAX_TEST_NAME - 1] = '\0';
    e->fn = fn;
    e->passed = false;
    e->duration_ms = 0;
    return 0;
}

int test_run_all(TestState* ts) {
    if (!ts) return -1;

    ts->passed = 0;
    ts->failed = 0;
    printf("[Test] Running %d tests...\n", ts->test_count);

    for (int i = 0; i < ts->test_count; i++) {
        TestEntry* e = &ts->tests[i];
        clock_t start = clock();
        int result = e->fn();
        clock_t end = clock();
        e->duration_ms = (long)((end - start) * 1000 / CLOCKS_PER_SEC);
        e->passed = (result == 0);

        printf("  %-40s %s (%ldms)", e->name, e->passed ? "[PASS]" : "[FAIL]", e->duration_ms);
        if (!e->passed) printf(" rc=%d", result);
        printf("\n");
        if (e->passed) ts->passed++; else ts->failed++;
    }

    test_report(ts);
    return ts->failed;
}

int test_run_suite(TestState* ts, const char* suite_name) {
    if (!ts || !suite_name) return -1;
    int ran = 0;
    int suite_passed = 0;
    int suite_failed = 0;

    for (int i = 0; i < ts->test_count; i++) {
        if (strstr(ts->tests[i].name, suite_name) != NULL) {
            TestEntry* e = &ts->tests[i];
            clock_t start = clock();
            int result = e->fn();
            clock_t end = clock();
            e->duration_ms = (long)((end - start) * 1000 / CLOCKS_PER_SEC);
            e->passed = (result == 0);
            printf("  %-40s %s (%ldms)\n", e->name, e->passed ? "[PASS]" : "[FAIL]", e->duration_ms);
            if (e->passed) suite_passed++; else suite_failed++;
            ran++;
        }
    }

    printf("[Suite %s] %d tests: %d passed, %d failed\n", suite_name, ran, suite_passed, suite_failed);
    return suite_failed;
}

void test_report(TestState* ts) {
    if (!ts) return;
    printf("\n[Test Report] %d total, %d passed, %d failed, %d skipped\n",
           ts->test_count, ts->passed, ts->failed, ts->skipped);
}

int test_assert(TestState* ts, bool condition, const char* msg) {
    if (!ts) return -1;
    if (!condition) {
        printf("[ASSERT] FAIL: %s\n", msg ? msg : "assertion failed");
        ts->failed++;
        return -1;
    }
    return 0;
}

static TestState state = {0};

TestState* test_module_state(void) {
    return &state;
}

Module* test_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "test", &state, test_init, test_run, test_cleanup);
    }
    return &m;
}
