/* Dummy-handler tranche 35: structure-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a container, registration, tier,
 * recovery, or restriction, and nothing is created,
 * registered, classified, enabled, thrown, recovered, or
 * enforced by message. */
#include "container.h"
#include "containers.h"
#include "constructor.h"
#include "spine.h"
#include "jump.h"
#include "restrict.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void reject_all_types(int (*handler)(const Message*),
                             const void* payload, size_t size) {
    Message msg = notify(payload, size);
    msg.type = MSG_REQUEST;
    assert(handler(&msg) == -1);
    msg = notify(payload, size - 1);
    assert(handler(&msg) == -1);
    msg = notify(payload, size);
    msg.size = size + 1;
    assert(handler(&msg) == -1);
    assert(handler(NULL) == -1);
}

static void test_container(void) {
    assert(sizeof(ContainerReportMsg) <= MAX_MESSAGE_SIZE);
    ContainerState* s = container_module_state();
    container_init(s);
    assert(s->c.name[0] == '\0' && s->c.data == NULL);
    assert(container_count(s) == 0 && container_count(NULL) == SIZE_MAX);
    assert(container_name(NULL) == NULL);

    ContainerReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "reported");
    good.capacity = 8;
    good.count = 3;
    good.element_size = 4;
    good.is_dynamic = 1;
    good.container_count = 2;
    good.resize_count = 1;
    Message msg = notify(&good, sizeof(good));
    assert(container_handle_message(&msg) == 0);
    assert(strcmp(s->c.name, "reported") == 0);
    assert(s->c.data == NULL); /* contents unreported */
    assert(s->c.capacity == 8 && s->c.count == 3);
    assert(s->container_count == 2 && s->resize_count == 1);
    /* Unreported contents are never fabricated or used. */
    int value = 7;
    assert(container_get(s, 0) == NULL);
    assert(container_set(s, 0, &value) == -1);
    assert(container_push(s, &value) == -1);
    assert(container_pop(s, &value) == -1);
    assert(container_resize(s, 16) == -1);
    assert(s->c.count == 3 && s->c.capacity == 8);

    ContainerReportMsg bad = good;
    bad.count = 9; /* past capacity */
    msg = notify(&bad, sizeof(bad));
    assert(container_handle_message(&msg) == -1);
    bad = good;
    bad.element_size = 0;
    msg = notify(&bad, sizeof(bad));
    assert(container_handle_message(&msg) == -1);
    bad = good;
    bad.is_dynamic = 2;
    msg = notify(&bad, sizeof(bad));
    assert(container_handle_message(&msg) == -1);
    bad = good;
    bad.container_count = 0; /* a container, no creation */
    msg = notify(&bad, sizeof(bad));
    assert(container_handle_message(&msg) == -1);
    bad = good;
    bad.capacity = INT64_MAX;
    bad.element_size = INT64_MAX; /* byte size wraps */
    msg = notify(&bad, sizeof(bad));
    assert(container_handle_message(&msg) == -1);
    bad = good;
    memset(bad.name, 'a', sizeof(bad.name)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(container_handle_message(&msg) == -1);
    bad = good;
    bad.name[20] = 'z'; /* garbage after the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(container_handle_message(&msg) == -1);
    assert(strcmp(s->c.name, "reported") == 0 && s->c.count == 3);
    reject_all_types(container_handle_message, &good, sizeof(good));

    /* An empty report records no container, totals kept. */
    ContainerReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    empty.container_count = 2;
    empty.resize_count = 1;
    msg = notify(&empty, sizeof(empty));
    assert(container_handle_message(&msg) == 0);
    assert(s->c.name[0] == '\0' && s->container_count == 2);

    /* Explicit create/push/pop/resize are exact. */
    assert(container_create(s, "ints", sizeof(int), 2) == 0);
    assert(s->container_count == 3 && s->c.count == 0);
    int a = 10, b = 20, c = 30, out = 0;
    assert(container_push(s, &a) == 0);
    assert(container_push(s, &b) == 0);
    assert(container_push(s, &c) == 0); /* grows exactly */
    assert(s->c.capacity == 4 && s->resize_count == 2);
    assert(*(int*)container_get(s, 1) == 20);
    assert(container_set(s, 1, &a) == 0);
    assert(*(int*)container_get(s, 1) == 10);
    assert(container_pop(s, &out) == 0 && out == 30);
    assert(container_resize(s, 1) == 0);
    assert(s->c.count == 1 && s->c.capacity == 1);
    /* Truncation and wrapping refuse, state untouched. */
    char long_name[40];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(container_create(s, long_name, sizeof(int), 2) == -1);
    assert(container_create(s, "", sizeof(int), 2) == -1);
    assert(container_create(s, "x", 0, 2) == -1);
    assert(container_create(s, "x", SIZE_MAX, 2) == -1);
    assert(container_resize(s, SIZE_MAX) == -1);
    assert(strcmp(s->c.name, "ints") == 0 && s->c.count == 1);
    for (int i = 0; i < 200; i++) container_run(s);
    assert(s->c.count == 1 && s->resize_count == 3);
    assert(container_destroy(s) == 0);
    assert(s->c.name[0] == '\0' && s->c.data == NULL);
    assert(s->container_count == 3); /* history stays */
    container_init(NULL);
    container_cleanup(s);
    assert(s->container_count == 0 && s->resize_count == 0);
}

static void test_containers(void) {
    assert(sizeof(ContainersReportMsg) <= MAX_MESSAGE_SIZE);
    ContainersState* s = containers_module_state();
    containers_init(s);
    assert(s->count == 0 && s->active_index == -1);
    assert(containers_count(NULL) == -1);

    ContainersReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "alpha");
    good.capacity = 4;
    good.count = 2;
    good.element_size = 8;
    good.is_dynamic = 0;
    Message msg = notify(&good, sizeof(good));
    assert(containers_handle_message(&msg) == 0);
    assert(s->count == 1 && s->active_index == 0);
    assert(s->containers[0].data == NULL); /* unreported */
    assert(s->containers[0].count == 2);

    /* A duplicate name rejects instead of shadowing. */
    msg = notify(&good, sizeof(good));
    assert(containers_handle_message(&msg) == -1);
    ContainersReportMsg bad = good;
    strcpy(bad.name, "beta");
    bad.count = 5;
    msg = notify(&bad, sizeof(bad));
    assert(containers_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "beta");
    bad.is_dynamic = -1;
    msg = notify(&bad, sizeof(bad));
    assert(containers_handle_message(&msg) == -1);
    assert(s->count == 1);
    reject_all_types(containers_handle_message, &good, sizeof(good));

    /* Explicit add/get/remove keep the selection exact. */
    assert(containers_add(s, "beta", sizeof(int), 2) == 0);
    assert(containers_add(s, "gamma", sizeof(int), 2) == 0);
    assert(containers_add(s, "beta", sizeof(int), 2) == -1);
    char long_name[40];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(containers_add(s, long_name, sizeof(int), 2) == -1);
    assert(s->count == 3 && s->active_index == 2);
    assert(containers_get(s, "alpha") == &s->containers[0]);
    assert(s->active_index == 0);
    assert(containers_get(s, "missing") == NULL);
    assert(s->active_index == 0); /* miss selects nothing */
    /* Removing the selected entry clears the selection
     * instead of pointing at the swapped-in entry. */
    assert(containers_remove(s, "alpha") == 0);
    assert(s->count == 2 && s->active_index == -1);
    assert(containers_get(s, "gamma") == &s->containers[0]);
    assert(s->active_index == 0);
    assert(containers_remove(s, "beta") == 0);
    assert(s->count == 1 && s->active_index == 0);
    assert(strcmp(s->containers[0].name, "gamma") == 0);
    assert(containers_remove(s, "missing") == -1);
    for (int i = 0; i < 200; i++) containers_run(s);
    assert(s->count == 1 && s->active_index == 0);
    containers_init(NULL);
    containers_cleanup(s);
    assert(s->count == 0 && s->active_index == -1);
}

static void test_constructor(void) {
    assert(sizeof(ConstructorReportMsg) <= MAX_MESSAGE_SIZE);
    ConstructorState* s = constructor_module_state();
    constructor_init(s);
    assert(s->registration_count == 0 && s->auto_registered == 0);
    assert(constructor_get_count() == 0);

    ConstructorReportMsg good;
    memset(&good, 0, sizeof(good));
    good.registration_count = 3;
    good.auto_registered = 1;
    good.order_index = 2;
    Message msg = notify(&good, sizeof(good));
    assert(constructor_handle_message(&msg) == 0);
    assert(s->registration_count == 3 && s->order_index == 2);
    assert(constructor_get_count() == 3);

    ConstructorReportMsg bad = good;
    bad.order_index = 3; /* names no registration */
    msg = notify(&bad, sizeof(bad));
    assert(constructor_handle_message(&msg) == -1);
    bad = good;
    bad.auto_registered = 0;
    msg = notify(&bad, sizeof(bad));
    assert(constructor_handle_message(&msg) == -1);
    bad = good;
    bad.registration_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(constructor_handle_message(&msg) == -1);
    assert(s->registration_count == 3);
    reject_all_types(constructor_handle_message, &good, sizeof(good));

    /* Explicit auto-registration is exact. */
    constructor_auto_register();
    assert(s->registration_count == 4 && s->order_index == 3);
    assert(s->auto_registered == 1);
    for (int i = 0; i < 200; i++) constructor_run(s);
    assert(s->registration_count == 4);
    constructor_init(NULL);
    constructor_cleanup(s);
    assert(s->registration_count == 0 && s->order_index == 0);
    assert(s->auto_registered == 0);
}

static void test_spine(void) {
    assert(sizeof(SpineReportMsg) <= MAX_MESSAGE_SIZE);
    SpineState* s = spine_module_state();
    spine_init(s);
    /* Declared classification, exact counts, none enabled. */
    assert(spine_get_tier(s, "kernel") == SPINE_TIER_CORE);
    assert(spine_get_tier(s, "faith") == SPINE_TIER_SUPPORT);
    assert(spine_get_tier(s, "unlisted") == SPINE_TIER_UNKNOWN);
    assert(s->core_count == 7 && s->support_count == 5);
    assert(s->experimental_count == 0);
    for (int i = 0; i < s->entry_count; i++) {
        assert(s->entries[i].enabled == 0);
        assert(s->entries[i].advisory_only == 0);
    }
    int seeded = s->entry_count;

    SpineReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.module_name, "reported_module");
    good.tier = SPINE_TIER_EXPERIMENTAL;
    good.enabled = 1;
    good.advisory_only = 1;
    Message msg = notify(&good, sizeof(good));
    assert(spine_handle_message(&msg) == 0);
    assert(s->entry_count == seeded + 1);
    assert(s->experimental_count == 1); /* exact on append */
    assert(spine_get_tier(s, "reported_module") ==
           SPINE_TIER_EXPERIMENTAL);

    /* A duplicate name rejects instead of replacing. */
    msg = notify(&good, sizeof(good));
    assert(spine_handle_message(&msg) == -1);
    SpineReportMsg bad = good;
    strcpy(bad.module_name, "kernel"); /* already recorded */
    msg = notify(&bad, sizeof(bad));
    assert(spine_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.module_name, "other");
    bad.tier = SPINE_TIER_DEPRECATED + 1;
    msg = notify(&bad, sizeof(bad));
    assert(spine_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.module_name, "other");
    bad.enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(spine_handle_message(&msg) == -1);
    assert(s->entry_count == seeded + 1);
    reject_all_types(spine_handle_message, &good, sizeof(good));

    /* Explicit set derives counts exactly, enables nothing. */
    assert(spine_set_tier(s, "new_module", SPINE_TIER_CORE) == 0);
    assert(s->core_count == 8);
    assert(spine_set_tier(s, "new_module",
                          SPINE_TIER_EXPERIMENTAL) == 0);
    assert(s->core_count == 7 && s->experimental_count == 2);
    char long_name[80];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(spine_set_tier(s, long_name, SPINE_TIER_CORE) == -1);
    assert(spine_set_tier(s, "x", (SpineTier)99) == -1);
    /* Setters on an undefined module invent nothing. */
    assert(spine_set_enabled(s, "undefined", 1) == -1);
    assert(spine_set_advisory_only(s, "undefined", 1) == -1);
    assert(spine_get_tier(s, "undefined") == SPINE_TIER_UNKNOWN);
    assert(spine_set_enabled(s, "new_module", 2) == -1);
    assert(spine_set_enabled(s, "new_module", 1) == 0);
    assert(spine_set_advisory_only(s, "new_module", 1) == 0);
    assert(strcmp(spine_tier_name(SPINE_TIER_CORE), "core") == 0);
    assert(strcmp(spine_tier_name((SpineTier)99), "unknown") == 0);
    for (int i = 0; i < 200; i++) spine_run(s);
    assert(s->core_count == 7 && s->experimental_count == 2);
    spine_init(NULL);
    spine_cleanup(s);
    assert(s->entry_count == 0 && s->core_count == 0);
}

static void test_jump(void) {
    assert(sizeof(JumpReportMsg) <= MAX_MESSAGE_SIZE);
    JumpState* s = jump_module_state();
    jump_init(s);
    assert(s->error_count == 0 && s->has_recovery == 0);
    assert(jump_error_count(s) == 0 && jump_error_count(NULL) == -1);

    JumpReportMsg good;
    memset(&good, 0, sizeof(good));
    good.error_count = 3;
    good.recovery_count = 2;
    good.last_error_code = 42;
    good.has_recovery = 1;
    Message msg = notify(&good, sizeof(good));
    assert(jump_handle_message(&msg) == 0);
    assert(s->error_count == 3 && s->recovery_count == 2);
    assert(s->last_error_code == 42 && s->has_recovery == 1);

    JumpReportMsg bad = good;
    bad.recovery_count = 4; /* more recoveries than errors */
    msg = notify(&bad, sizeof(bad));
    assert(jump_handle_message(&msg) == -1);
    bad = good;
    bad.last_error_code = 0;
    msg = notify(&bad, sizeof(bad));
    assert(jump_handle_message(&msg) == -1);
    bad = good;
    bad.has_recovery = 2;
    msg = notify(&bad, sizeof(bad));
    assert(jump_handle_message(&msg) == -1);
    assert(s->error_count == 3);
    reject_all_types(jump_handle_message, &good, sizeof(good));

    /* Ticking simulates no error and recovers nothing. */
    for (int i = 0; i < 200; i++) jump_run(s);
    assert(s->error_count == 3 && s->recovery_count == 2);
    /* A callee cannot establish a recovery point. */
    assert(jump_try(s) == -1);
    assert(jump_try(NULL) == -1);
    /* Throw records exactly and jumps nowhere. */
    jump_throw(s, 7);
    assert(s->error_count == 4 && s->last_error_code == 7);
    assert(s->recovery_count == 2);
    jump_throw(s, 0);
    jump_throw(NULL, 7);
    assert(s->error_count == 4);
    jump_init(NULL);
    jump_cleanup(s);
    assert(s->error_count == 0 && s->has_recovery == 0);
}

static void test_restrict(void) {
    assert(sizeof(RestrictReportMsg) <= MAX_MESSAGE_SIZE);
    RestrictState* s = restrict_module_state();
    restrict_init(s);
    /* No invented enforcement level or time. */
    assert(s->active_restrictions == 0);
    assert(s->enforcement_level == 0.0f && s->last_enforced == 0);
    assert(restrict_get_count(s) == 0);
    assert(restrict_get_count(NULL) == -1);

    RestrictReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.rule, "delete");
    good.severity = 0.5f;
    good.enforcement_level = 0.8f;
    good.last_enforced = 1700000000;
    Message msg = notify(&good, sizeof(good));
    assert(restrict_handle_message(&msg) == 0);
    assert(s->active_restrictions == 1);
    assert(strcmp(s->restrictions[0].rule, "delete") == 0);
    assert(s->enforcement_level == 0.8f);
    assert(s->last_enforced == 1700000000);

    /* A duplicate rule rejects instead of shadowing. */
    msg = notify(&good, sizeof(good));
    assert(restrict_handle_message(&msg) == -1);
    RestrictReportMsg bad = good;
    strcpy(bad.rule, "write");
    bad.severity = 1.5f; /* clamped before, rejects now */
    msg = notify(&bad, sizeof(bad));
    assert(restrict_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.rule, "write");
    bad.severity = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(restrict_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.rule, "write");
    bad.enforcement_level = -0.1f;
    msg = notify(&bad, sizeof(bad));
    assert(restrict_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.rule, "write");
    bad.last_enforced = -1;
    msg = notify(&bad, sizeof(bad));
    assert(restrict_handle_message(&msg) == -1);
    assert(s->active_restrictions == 1);
    reject_all_types(restrict_handle_message, &good, sizeof(good));

    /* An empty rule reports the totals only. */
    RestrictReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.enforcement_level = 1.0f;
    totals.last_enforced = 1700000100;
    msg = notify(&totals, sizeof(totals));
    assert(restrict_handle_message(&msg) == 0);
    assert(s->active_restrictions == 1);
    assert(s->enforcement_level == 1.0f);
    assert(s->last_enforced == 1700000100);

    /* Explicit add/check/remove are exact. */
    assert(restrict_add(s, "write", 0.25f) == 1);
    assert(restrict_add(s, "write", 0.25f) == -1);
    char long_rule[80];
    memset(long_rule, 'r', sizeof(long_rule) - 1);
    long_rule[sizeof(long_rule) - 1] = '\0';
    assert(restrict_add(s, long_rule, 0.5f) == -1);
    assert(restrict_add(s, "x", 2.0f) == -1);
    float severity = -1.0f;
    assert(restrict_check(s, "please delete this", &severity) == 1);
    assert(severity == 0.5f);
    assert(restrict_check(s, "please read this", &severity) == 0);
    assert(severity == 0.0f);
    assert(restrict_check(s, NULL, &severity) == -1);
    assert(restrict_check(NULL, "delete", &severity) == -1);
    restrict_set_enforcement(s, 2.0f); /* no clamping */
    assert(s->enforcement_level == 1.0f);
    restrict_set_enforcement(s, 0.5f);
    assert(restrict_check(s, "delete", &severity) == 1);
    assert(severity == 0.25f);
    assert(restrict_remove(s, 0) == 0);
    assert(s->active_restrictions == 1);
    assert(strcmp(s->restrictions[0].rule, "write") == 0);
    assert(s->restrictions[1].rule[0] == '\0'); /* tail cleared */
    assert(restrict_remove(s, 5) == -1);
    /* Ticking enforces nothing and stamps no time. */
    for (int i = 0; i < 200; i++) restrict_run(s);
    assert(s->last_enforced == 1700000100);
    restrict_init(NULL);
    restrict_cleanup(s);
    assert(s->active_restrictions == 0);
    assert(s->enforcement_level == 0.0f && s->last_enforced == 0);
}

int main(void) {
    test_container();
    test_containers();
    test_constructor();
    test_spine();
    test_jump();
    test_restrict();
    printf("test_structure_handlers: all passed\n");
    return 0;
}
