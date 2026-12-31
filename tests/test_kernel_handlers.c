/* Dummy-handler tranche 43: kernel-cluster handler
 * contracts. Every handler is a totals-only assertion
 * validated exactly against current live state; unknown
 * types and malformed payloads reject (-1) with state
 * untouched, and accepting mutates nothing either.
 * Arbitration, routing, supervision, homeostasis, and
 * registry tables change only through the explicit
 * module APIs. */
#include "scheduler.h"
#include "router.h"
#include "reactor.h"
#include "accumulators.h"
#include "modules.h"
#include "x_macros_module.h"
#include "tests.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Stub for the symbol tests.c references but this test
 * never links (test_migration precedent): suite
 * registration is unavailable here and must say so,
 * leaving suites_registered unset and retryable. */
int cognitive_tests_register_all(void) { return -1; }

static Message request(const void* payload, size_t size) {
    Message msg; memset(&msg,0,sizeof msg); msg.type=MSG_REQUEST; msg.size=size;
        memcpy(msg.data,payload,size); return msg;
}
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

static void test_scheduler(void) {
    assert(sizeof(SchedulerReportMsg) <= MAX_MESSAGE_SIZE);
    SchedulerState* s = scheduler_module_state();
    scheduler_init(s);
    scheduler_init(NULL);

    SchedulerReportMsg good;
    memset(&good, 0, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(scheduler_handle_message(&msg) == 0);
    reject_all_types(scheduler_handle_message, &good, sizeof(good));

    /* Explicit arbitration, then exact totals. */
    assert(scheduler_register_capability(s, "planner", 1) == 0);
    assert(scheduler_register_capability(s, "memory", 0) == 0);
    assert(scheduler_set_capability_enabled(s, "memory", 0) == 0);
    SchedulerWork work;
    memset(&work, 0, sizeof(work));
    work.id = 7;
    strcpy(work.capability, "planner");
    work.urgency = 0.5;
    assert(scheduler_submit_work(s, &work) == 0);

    memset(&good, 0, sizeof(good));
    good.capability_count = 2;
    good.enabled_capability_count = 1;
    good.pending_count = 1;
    good.submitted = 1;
    static SchedulerState before;
    before = *s;
    msg = notify(&good, sizeof(good));
    assert(scheduler_handle_message(&msg) == 0);
    assert(memcmp(&before, s, sizeof(before)) == 0);

    /* Claiming a selection rejects, pending work untouched. */
    SchedulerReportMsg bad = good;
    bad.selected = 1;
    bad.pending_count = 0;
    bad.last_selected_id = 7;
    msg = notify(&bad, sizeof(bad));
    assert(scheduler_handle_message(&msg) == -1);
    assert(memcmp(&before, s, sizeof(before)) == 0);

    SchedulerWork selected;
    assert(scheduler_next_work(s, 1000, &selected) == 1);
    assert(selected.id == 7);
    scheduler_cleanup(s);
    assert(s->capability_count == 0 && s->pending_count == 0);
}

static void test_router(void) {
    assert(sizeof(RouterReportMsg) <= MAX_MESSAGE_SIZE);
    RouterState* r = router_module_state();
    router_init(r);
    router_init(NULL);

    RouterReportMsg good;
    memset(&good, 0, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(router_handle_message(&msg) == 0);
    reject_all_types(router_handle_message, &good, sizeof(good));

    /* Explicit rules/signals; oversize and non-finite
     * inputs reject instead of truncating into collisions. */
    char long_name[80];
    memset(long_name, 'x', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(router_allow(r, long_name, "cognition", "*", 1, 0) == -1);
    assert(router_allow(r, "vision", "cognition", "*", 1, 0) == 0);
    assert(router_add_signal(r, "vision", "cognition", NAN) == -1);
    assert(router_add_signal(r, "vision", "cognition", 0.5f) == 0);
    assert(router_select(r) != NULL);

    memset(&good, 0, sizeof(good));
    good.rule_count = 1;
    good.signal_count = 1;
    good.active_signal_count = 1;
    strcpy(good.current_target, "cognition");
    static RouterState before;
    before = *r;
    msg = notify(&good, sizeof(good));
    assert(router_handle_message(&msg) == 0);
    assert(memcmp(&before, r, sizeof(before)) == 0);

    /* Claiming a routed signal rejects; signal stays active. */
    RouterReportMsg bad = good;
    bad.routed_count = 1;
    bad.active_signal_count = 0;
    msg = notify(&bad, sizeof(bad));
    assert(router_handle_message(&msg) == -1);
    assert(memcmp(&before, r, sizeof(before)) == 0);
    /* Non-zero padding after the target is malformed. */
    bad = good;
    bad.current_target[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(router_handle_message(&msg) == -1);

    router_run(r);
    assert(r->routed_count == 1);
    router_cleanup(r);
    assert(r->rule_count == 0 && r->signal_count == 0);
}

static void test_reactor(void) {
    assert(sizeof(ReactorReportMsg) <= MAX_MESSAGE_SIZE);
    ReactorState* s = reactor_module_state();
    reactor_init(s);
    reactor_init(NULL);
    assert(s->default_failure_threshold == 3);
    assert(s->max_restarts == 3);

    ReactorReportMsg good;
    memset(&good, 0, sizeof(good));
    good.default_failure_threshold = 3;
    good.max_restarts = 3;
    Message msg = notify(&good, sizeof(good));
    assert(reactor_handle_message(&msg) == 0);
    reject_all_types(reactor_handle_message, &good, sizeof(good));

    /* Explicit supervision; oversize names never truncate
     * into another module's entry, negative thresholds
     * create nothing. */
    char long_name[40];
    memset(long_name, 'x', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    reactor_note_handler_result(long_name, -1);
    reactor_set_failure_threshold("kernel_test_mod", -1);
    assert(s->supervised_count == 0);
    reactor_set_failure_threshold("kernel_test_mod", 5);
    reactor_note_handler_result("kernel_test_mod", 0);
    reactor_note_handler_result("kernel_test_mod", -1);

    memset(&good, 0, sizeof(good));
    good.supervised_count = 1;
    good.default_failure_threshold = 3;
    good.max_restarts = 3;
    good.handler_calls = 2;
    good.handler_failures = 1;
    static ReactorState before;
    before = *s;
    msg = notify(&good, sizeof(good));
    assert(reactor_handle_message(&msg) == 0);
    assert(memcmp(&before, s, sizeof(before)) == 0);

    /* Claiming a restart or a stop rejects untouched. */
    ReactorReportMsg bad = good;
    bad.restarts_total = 1;
    msg = notify(&bad, sizeof(bad));
    assert(reactor_handle_message(&msg) == -1);
    bad = good;
    bad.stop_requested = 1;
    msg = notify(&bad, sizeof(bad));
    assert(reactor_handle_message(&msg) == -1);
    bad = good;
    bad.stop_requested = 2;
    msg = notify(&bad, sizeof(bad));
    assert(reactor_handle_message(&msg) == -1);
    assert(memcmp(&before, s, sizeof(before)) == 0);
    assert(s->stop_requested == 0);

    reactor_cleanup(s);
    assert(s->supervised_count == 0);
    assert(s->default_failure_threshold == 3);
}

static void test_accumulators(void) {
    assert(sizeof(AccumulatorsReportMsg) <= MAX_MESSAGE_SIZE);
    AccumulatorsState* s = accumulators_module_state();
    accumulators_init(s);
    accumulators_init(NULL);

    AccumulatorsReportMsg good;
    memset(&good, 0, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(accumulators_handle_message(&msg) == 0);
    reject_all_types(accumulators_handle_message,
                     &good, sizeof(good));

    /* Non-finite or out-of-range creation rejects. */
    assert(accumulator_create("bad", NAN, 0.0f, 0.0f, 1.0f) != AGI_OK);
    assert(accumulator_create("bad", 2.0f, 0.0f, 0.0f, 1.0f) != AGI_OK);
    assert(accumulator_create("bad", 0.5f, -1.0f, 0.0f, 1.0f) != AGI_OK);
    assert(s->count == 0);
    assert(accumulator_create("load", 0.0f, 0.0f, 0.0f, 10.0f) == AGI_OK);
    accumulator_add("load", 3.0f);
    /* A non-finite feed changes nothing, watchdog included. */
    accumulator_add("load", NAN);
    assert(accumulator_get("load") == 3.0f);
    assert(accumulator_set_max_add("load", NAN) != AGI_OK);
    assert(accumulator_on_threshold("load", NAN, 0) != AGI_OK);
    assert(accumulator_pid("load", NAN, 0.0f, 0.0f, 0) == 0.0f);

    memset(&good, 0, sizeof(good));
    good.count = 1;
    good.active_count = 1;
    static AccumulatorsState before;
    before = *s;
    msg = notify(&good, sizeof(good));
    assert(accumulators_handle_message(&msg) == 0);
    assert(memcmp(&before, s, sizeof(before)) == 0);

    /* Claiming an alert rejects; value untouched. */
    AccumulatorsReportMsg bad = good;
    bad.threshold_alerts = 1;
    msg = notify(&bad, sizeof(bad));
    assert(accumulators_handle_message(&msg) == -1);
    assert(memcmp(&before, s, sizeof(before)) == 0);

    accumulators_cleanup(s);
    assert(s->count == 0);
}

static void test_modules(void) {
    assert(sizeof(ModulesReportMsg) <= MAX_MESSAGE_SIZE);
    ModulesState* m = modules_module_state();
    modules_init(m);
    modules_init(NULL);
    assert(m->auto_discovery == 1);

    ModulesReportMsg good;
    memset(&good, 0, sizeof(good));
    good.auto_discovery = 1;
    Message msg = notify(&good, sizeof(good));
    assert(modules_handle_message(&msg) == 0);
    reject_all_types(modules_handle_message, &good, sizeof(good));

    /* Duplicates and oversize names reject, never shadow
     * or truncate. */
    char long_name[40];
    memset(long_name, 'x', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(modules_register(m, long_name, 1) == -1);
    assert(modules_register(m, "kernel_test_mod", 1) == 0);
    assert(modules_register(m, "kernel_test_mod", 2) == -1);
    assert(modules_get_state(m, "kernel_test_mod") == MOD_STATE_INIT);
    assert(modules_get_state(m, "no_such") == MOD_STATE_ERROR);
    assert(modules_get_state(NULL, "kernel_test_mod") ==
           MOD_STATE_ERROR);

    memset(&good, 0, sizeof(good));
    good.module_count = 1;
    good.auto_discovery = 1;
    strcpy(good.last_loaded, "kernel_test_mod");
    static ModulesState before;
    before = *m;
    msg = notify(&good, sizeof(good));
    assert(modules_handle_message(&msg) == 0);
    assert(memcmp(&before, m, sizeof(before)) == 0);

    /* Claiming another registration rejects untouched. */
    ModulesReportMsg bad = good;
    bad.module_count = 2;
    strcpy(bad.last_loaded, "other");
    msg = notify(&bad, sizeof(bad));
    assert(modules_handle_message(&msg) == -1);
    assert(memcmp(&before, m, sizeof(before)) == 0);

    /* Without the full registry linked, register-all is
     * unavailable and changes nothing here. */
    modules_register_all();
    assert(memcmp(&before, m, sizeof(before)) == 0);

    assert(modules_unregister(m, "kernel_test_mod") == 0);
    modules_cleanup(m);
    assert(m->module_count == 0);
}

static void test_x_macros(void) {
    assert(sizeof(XMacrosReportMsg) <= MAX_MESSAGE_SIZE);
    XMacrosState* xs = x_macros_module_state();
    x_macros_init(xs);
    x_macros_init(NULL);
    assert(xs->module_count > 0);
    assert(xs->list_generated == 0);

    XMacrosReportMsg good;
    memset(&good, 0, sizeof(good));
    good.module_count = xs->module_count;
    good.declared_count = xs->module_count;
    Message msg = notify(&good, sizeof(good));
    assert(x_macros_handle_message(&msg) == 0);
    reject_all_types(x_macros_handle_message, &good, sizeof(good));

    /* Claiming a generated list rejects; nothing generates. */
    XMacrosReportMsg bad = good;
    bad.list_generated = 1;
    bad.last_list_len = 10;
    msg = notify(&bad, sizeof(bad));
    assert(x_macros_handle_message(&msg) == -1);
    assert(xs->list_generated == 0 && xs->last_list[0] == '\0');
    bad = good;
    bad.declared_count = xs->module_count + 1;
    msg = notify(&bad, sizeof(bad));
    assert(x_macros_handle_message(&msg) == -1);

    /* Explicit generation produces the full list. */
    x_macros_run(xs);
    assert(xs->list_generated == 1);
    assert(strstr(xs->last_list, "scheduler") != NULL);
    assert(strstr(xs->last_list, "x_macros") != NULL);
    memset(&good, 0, sizeof(good));
    good.module_count = xs->module_count;
    good.declared_count = xs->module_count;
    good.last_list_len = (int64_t)strlen(xs->last_list);
    good.list_generated = 1;
    msg = notify(&good, sizeof(good));
    assert(x_macros_handle_message(&msg) == 0);

    x_macros_cleanup(xs);
    assert(xs->list_generated == 0 && xs->last_list[0] == '\0');
}

static void test_tests(void) {
    assert(sizeof(TestsReportMsg) <= MAX_MESSAGE_SIZE);
    TestsState* t = tests_module_state();
    tests_init(t);
    tests_init(NULL);

    TestsReportMsg good;
    memset(&good, 0, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(tests_handle_message(&msg) == 0);
    reject_all_types(tests_handle_message, &good, sizeof(good));

    /* Exact re-registration is idempotent; the same
     * capability under another module rejects. */
    assert(tests_capability_register(t, "mod_a", "cap_a") == 0);
    assert(tests_capability_register(t, "mod_a", "cap_a") == 0);
    assert(tests_capability_register(t, "mod_b", "cap_a") == -1);
    char long_cap[64];
    memset(long_cap, 'x', sizeof(long_cap) - 1);
    long_cap[sizeof(long_cap) - 1] = '\0';
    assert(tests_capability_register(t, "mod_a", long_cap) == -1);
    assert(t->capability_test_count == 1);
    assert(tests_capability_record_result(t, "cap_a", 1) == 0);
    assert(tests_capability_score(t) == 1);

    memset(&good, 0, sizeof(good));
    good.capability_test_count = 1;
    good.passed = 1;
    good.score = 1;
    static TestsState before;
    before = *t;
    msg = notify(&good, sizeof(good));
    assert(tests_handle_message(&msg) == 0);
    assert(memcmp(&before, t, sizeof(before)) == 0);

    /* Claiming registered suites or more passes rejects. */
    TestsReportMsg bad = good;
    bad.suites_registered = 1;
    msg = notify(&bad, sizeof(bad));
    assert(tests_handle_message(&msg) == -1);
    bad = good;
    bad.passed = 2;
    bad.score = 2;
    msg = notify(&bad, sizeof(bad));
    assert(tests_handle_message(&msg) == -1);
    assert(memcmp(&before, t, sizeof(before)) == 0);

    /* Suite registration unavailable here (stub): it
     * fails honestly and stays retryable. */
    assert(tests_register_all() == -1);
    assert(t->suites_registered == 0);

    tests_cleanup(t);
    assert(t->capability_test_count == 0 && t->passed == 0);
}

/* Handler tranche 1: MSG_REQUEST commands invoke real APIs. */
static void test_commands(void) {
    RouterState* r=router_module_state(); router_init(r);
    RouterCmdMsg rc; memset(&rc,0,sizeof rc); rc.magic=ROUTER_CMD_MAGIC; rc.op=ROUTER_CMD_ALLOW;
    strcpy(rc.source,"a"); strcpy(rc.target,"b"); strcpy(rc.signal_type,"notify"); rc.allowed=1;
    Message m=request(&rc,sizeof rc); assert(router_handle_message(&m)==0 && r->rule_count==1);
    rc.op=ROUTER_CMD_SIGNAL; rc.priority=1.0f; m=request(&rc,sizeof rc);
    assert(router_handle_message(&m)==0 && r->signal_count==1);
    rc.op=ROUTER_CMD_RUN; m=request(&rc,sizeof rc);
    assert(router_handle_message(&m)==0 && r->routed_count==1 && strcmp(r->current_target,"b")==0);
    rc.magic=0; m=request(&rc,sizeof rc); assert(router_handle_message(&m)==-1);

    SchedulerState* sc=scheduler_module_state(); scheduler_init(sc);
    SchedulerCmdMsg sm; memset(&sm,0,sizeof sm); sm.magic=SCHEDULER_CMD_MAGIC;
        sm.op=SCHEDULER_CMD_REGISTER;
    strcpy(sm.name,"cap"); m=request(&sm,sizeof sm);
        assert(scheduler_handle_message(&m)==0 && sc->capability_count==1);
    sm.op=SCHEDULER_CMD_SUBMIT; sm.work_id=7; sm.urgency=0.5f; m=request(&sm,sizeof sm);
    assert(scheduler_handle_message(&m)==0 && sc->pending_count==1);
    sm.op=SCHEDULER_CMD_NEXT; sm.now_ms=1000; m=request(&sm,sizeof sm);
    assert(scheduler_handle_message(&m)==0 && sc->last_selected_id==7 && sc->pending_count==0);
    sm.op=SCHEDULER_CMD_CANCEL; m=request(&sm,sizeof sm); assert(scheduler_handle_message(&m)==-1);

    ReactorState* re=reactor_module_state(); reactor_init(re);
    ReactorCmdMsg rm; memset(&rm,0,sizeof rm); rm.magic=REACTOR_CMD_MAGIC;
        rm.op=REACTOR_CMD_SET_THRESHOLD;
    strcpy(rm.name,"mod1"); rm.threshold=2; m=request(&rm,sizeof rm);
    assert(reactor_handle_message(&m)==0 && reactor_supervision_for("mod1")->failure_threshold==2);
    rm.op=REACTOR_CMD_NOTE_RESULT; rm.result=-1; m=request(&rm,sizeof rm);
    assert(reactor_handle_message(&m)==0
        && reactor_supervision_for("mod1")->consecutive_failures==1);

    ModulesState* mo=modules_module_state(); modules_init(mo);
    ModulesCmdMsg mm; memset(&mm,0,sizeof mm); mm.magic=MODULES_CMD_MAGIC;
        mm.op=MODULES_CMD_REGISTER;
    strcpy(mm.name,"newmod"); mm.priority=3; m=request(&mm,sizeof mm);
    assert(modules_handle_message(&m)==0 && mo->module_count>=1);
    mm.op=MODULES_CMD_UNREGISTER; m=request(&mm,sizeof mm);
    assert(modules_handle_message(&m)==0);
    m=request(&mm,sizeof mm); assert(modules_handle_message(&m)==-1);

    XMacrosState* x=x_macros_module_state(); x_macros_init(x);
    XMacrosCmdMsg xm; memset(&xm,0,sizeof xm); xm.magic=X_MACROS_CMD_MAGIC;
        xm.op=X_MACROS_CMD_GENERATE;
    m=request(&xm,sizeof xm);
        assert(x_macros_handle_message(&m)==0 && x->list_generated==1 && x->last_list[0]);

    TestsState* t=tests_module_state(); tests_init(t);
    TestsCmdMsg tm; memset(&tm,0,sizeof tm); tm.magic=TESTS_CMD_MAGIC; tm.op=TESTS_CMD_REGISTER;
    strcpy(tm.module_name,"router"); strcpy(tm.capability,"route"); m=request(&tm,sizeof tm);
    assert(tests_handle_message(&m)==0 && t->capability_test_count==1);
    tm.op=TESTS_CMD_RECORD; tm.passed=1; m=request(&tm,sizeof tm);
    assert(tests_handle_message(&m)==0 && t->passed==1 && tests_capability_score(t)==1);

    AccumulatorsState* a=accumulators_module_state(); accumulators_init(a);
    AccumulatorsCmdMsg am; memset(&am,0,sizeof am); am.magic=ACCUMULATORS_CMD_MAGIC;
        am.op=ACCUMULATORS_CMD_CREATE;
    strcpy(am.name,"energy"); am.setpoint=0.5f; am.min=0.0f; am.max=1.0f; m=request(&am,sizeof am);
    assert(accumulators_handle_message(&m)==0 && accumulator_find("energy"));
    am.op=ACCUMULATORS_CMD_ADD; am.delta=0.25f; m=request(&am,sizeof am);
    assert(accumulators_handle_message(&m)==0 && accumulator_get("energy")>0.7f);
    strcpy(am.name,"nope"); m=request(&am,sizeof am); assert(accumulators_handle_message(&m)==-1);
}

int main(void) {
    test_scheduler();
    test_router();
    test_reactor();
    test_accumulators();
    test_modules();
    test_x_macros();
    test_tests();
    test_commands();
    printf("test_kernel_handlers: OK\n");
    return 0;
}
