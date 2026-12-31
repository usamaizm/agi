#include "test.h"
#include "memory_safety.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static TestState state = {0};

static int test_field(const char* field, size_t size,
                      int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int test_counts_valid(const TestState* ts) {
    return ts->test_count >= 0 && ts->test_count <= MAX_TESTS &&
           ts->passed >= 0 && ts->failed >= 0 && ts->skipped >= 0;
}

void test_init(void* state_) {
    TestState* ts = (TestState*)state_;
    if (!ts) return;
    memset(ts, 0, sizeof(*ts));
}

void test_run(void* state_) {
    /* Ticking runs no test. */
    (void)state_;
}

void test_cleanup(void* state_) {
    test_init(state_);
}

int test_register(TestState* ts, const char* name, TestFn fn) {
    if (!ts || !name || name[0] == '\0' || !fn ||
        strlen(name) >= MAX_TEST_NAME || !test_counts_valid(ts)) {
        return -1;
    }
    for (int i = 0; i < ts->test_count; i++) {
        if (strcmp(ts->tests[i].name, name) == 0) {
            if (ts->tests[i].fn) return -1;
            /* Complete a reported-only entry exactly. */
            ts->tests[i].fn = fn;
            return 0;
        }
    }
    if (ts->test_count >= MAX_TESTS) return -1;
    TestEntry* e = &ts->tests[ts->test_count];
    memset(e, 0, sizeof(*e));
    safe_strcpy(e->name, name, sizeof(e->name));
    e->fn = fn;
    ts->test_count++;
    return 0;
}

/* Explicit runs print each actual result exactly as it
 * happens — the REPL run_tests command is built on this
 * output. Printing fabricates nothing: reported-only
 * entries print [SKIP], never a claimed pass or fail. */
static int test_run_entries(TestState* ts, const char* suite_name) {
    int passed = 0;
    int failed = 0;
    int skipped = 0;
    for (int i = 0; i < ts->test_count; i++) {
        if (suite_name &&
            strstr(ts->tests[i].name, suite_name) == NULL) {
            continue;
        }
        if (!ts->tests[i].fn) {
            printf("  %-40s [SKIP]\n", ts->tests[i].name);
            skipped++;
            continue;
        }
        clock_t start = clock();
        int result = ts->tests[i].fn();
        clock_t end = clock();
        ts->tests[i].duration_ms =
            (long)((end - start) * 1000 / CLOCKS_PER_SEC);
        ts->tests[i].passed = (result == 0);
        printf("  %-40s %s (%ldms)", ts->tests[i].name,
               ts->tests[i].passed ? "[PASS]" : "[FAIL]",
               ts->tests[i].duration_ms);
        if (!ts->tests[i].passed) printf(" rc=%d", result);
        printf("\n");
        if (ts->tests[i].passed) passed++; else failed++;
    }
    ts->passed = passed;
    ts->failed = failed;
    ts->skipped = skipped;
    return failed;
}

int test_run_all(TestState* ts) {
    if (!ts || !test_counts_valid(ts)) return -1;
    printf("[Test] Running %d tests...\n", ts->test_count);
    int failed = test_run_entries(ts, NULL);
    test_report(ts);
    return failed;
}

int test_run_suite(TestState* ts, const char* suite_name) {
    if (!ts || !suite_name || suite_name[0] == '\0' ||
        !test_counts_valid(ts)) {
        return -1;
    }
    int failed = test_run_entries(ts, suite_name);
    printf("[Suite %s] %d tests: %d passed, %d failed, "
           "%d skipped\n",
           suite_name, ts->passed + ts->failed + ts->skipped,
           ts->passed, ts->failed, ts->skipped);
    return failed;
}

void test_report(TestState* ts) {
    if (!ts) return;
    printf("\n[Test Report] %d total, %d passed, %d failed, "
           "%d skipped\n",
           ts->test_count, ts->passed, ts->failed, ts->skipped);
}

int test_assert(TestState* ts, bool condition, const char* msg) {
    if (!ts || !test_counts_valid(ts)) return -1;
    if (!condition) {
        printf("[ASSERT] FAIL: %s\n",
               msg ? msg : "assertion failed");
        ts->failed++;
        return -1;
    }
    return 0;
}


static int test_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(TestCmdMsg)) return -1;
    TestCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != TEST_CMD_MAGIC || !test_counts_valid(&state)) return -1;
    if (p.op == TEST_CMD_ASSERT) {
        if (p.condition != 0 && p.condition != 1) return -1;
        if (!test_field(p.name,sizeof(p.name),1)) return -1;
        return test_assert(&state,p.condition==1,p.name[0]?p.name:"assert");
    }
    if (p.op == TEST_CMD_QUERY) {
        if (!test_field(p.name,sizeof(p.name),0)) return -1;
        for (int i=0;i<state.test_count;i++) if (!strcmp(state.tests[i].name,p.name)) return 0;
        return -1;
    }
    if (p.op == TEST_CMD_RUN_ALL) {
        if (state.test_count == 0) return -1;
        return test_run_all(&state) == 0 ? 0 : -1;
    }
    return -1;
}
int test_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return test_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TestReportMsg)) {
        return -1;
    }
    TestReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    TestState* ts = &state;
    if (!test_field(payload.name, sizeof(payload.name), 1) ||
        !test_field(payload.current_suite,
                    sizeof(payload.current_suite), 1) ||
        payload.passed_total < 0 || payload.failed_total < 0 ||
        payload.skipped_total < 0 || !test_counts_valid(ts)) {
        return -1;
    }
    int append = payload.name[0] != '\0';
    if (append) {
        if ((payload.passed != 0 && payload.passed != 1) ||
            payload.duration_ms < 0 ||
            ts->test_count >= MAX_TESTS) {
            return -1;
        }
        for (int i = 0; i < ts->test_count; i++) {
            if (strcmp(ts->tests[i].name, payload.name) == 0) {
                return -1;
            }
        }
    } else if (payload.passed != 0 || payload.duration_ms != 0) {
        return -1;
    }
    if (append) {
        TestEntry* e = &ts->tests[ts->test_count];
        memset(e, 0, sizeof(*e));
        memcpy(e->name, payload.name, sizeof(e->name));
        e->fn = NULL; /* reported only, not callable */
        e->passed = payload.passed == 1;
        e->duration_ms = (long)payload.duration_ms;
        ts->test_count++;
    }
    ts->passed = payload.passed_total;
    ts->failed = payload.failed_total;
    ts->skipped = payload.skipped_total;
    memcpy(ts->current_suite, payload.current_suite,
           sizeof(ts->current_suite));
    return 0;
}

TestState* test_module_state(void) {
    return &state;
}

Module* test_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "test", &state, test_init, test_run,
                      test_cleanup);
    }
    return &m;
}
