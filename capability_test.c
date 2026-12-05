#include "capability_test.h"
#include "module.h"
#include "context.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static CapabilityTestState state = {0};

void capability_test_init(void* state_ptr) {
    CapabilityTestState* ct = (CapabilityTestState*)state_ptr;
    if (!ct) return;
    memset(ct, 0, sizeof(CapabilityTestState));
    printf("[CapabilityTest] Module initialized\n");
}

void capability_test_run(void* state_ptr) {
    CapabilityTestState* ct = (CapabilityTestState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ct || !ctx) return;

    if (ct->test_count > 0) {
        float pass_rate = ct->test_count > 0 ? (float)ct->passed / (ct->passed + ct->failed + 1) : 0.0f;
        emit_action(ctx, ACTION_REWARD, pass_rate * 0.1f, 0);
    }
}

void capability_test_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int capability_test_register(CapabilityTestState* ct, const char* module_name, const char* capability) {
    if (!ct || !module_name || !capability || ct->test_count >= CAPABILITY_TEST_MAX_TESTS) return -1;
    CapabilityTestEntry* e = &ct->tests[ct->test_count++];
    strncpy(e->module_name, module_name, sizeof(e->module_name) - 1);
    e->module_name[sizeof(e->module_name) - 1] = '\0';
    strncpy(e->capability, capability, sizeof(e->capability) - 1);
    e->capability[sizeof(e->capability) - 1] = '\0';
    e->last_result = 0;
    e->run_count = 0;
    return ct->test_count - 1;
}

int capability_test_record_result(CapabilityTestState* ct, const char* capability, int passed) {
    if (!ct || !capability) return -1;
    for (int i = 0; i < ct->test_count; i++) {
        if (strcmp(ct->tests[i].capability, capability) == 0) {
            ct->tests[i].last_result = passed ? 1 : 0;
            ct->tests[i].run_count++;
            if (passed) ct->passed++; else ct->failed++;
            return 0;
        }
    }
    return -1;
}

int capability_test_score(CapabilityTestState* ct) {
    if (!ct) return 0;
    return ct->passed - ct->failed;
}

CapabilityTestState* capability_test_module_state(void) {
    return &state;
}

Module* capability_test_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "capability_test", &state, capability_test_init, capability_test_run, capability_test_cleanup);
    }
    return &m;
}
