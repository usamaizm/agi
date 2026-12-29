#include "runtime_orchestrator.h"
#include "task_executor.h"
#include "permission_manager.h"
#include "sandbox.h"
#include "health_monitor.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int starts, steps, stops;
    int fail_start, fail_step;
    int stop_id;
} Counts;

static int stop_order[4];
static int stop_count;
static void stop_record_cb(void *p) {
    Counts *c = p;
    c->stops++;
    stop_order[stop_count++] = c->stop_id;
}

static int start_cb(void *p) {
    Counts *c = p;
    c->starts++;
    return c->fail_start ? -9 : 0;
}
static int step_cb(void *p) {
    Counts *c = p;
    c->steps++;
    return c->fail_step ? -7 : 0;
}
static void stop_cb(void *p) { ((Counts *)p)->stops++; }
static int execute_cb(void *p, const char *payload) {
    int *n = p;
    (*n)++;
    return strcmp(payload, "retry") == 0 && *n == 1 ? -1 : 0;
}

static void test_start_failure_unwinds_started_components(void) {
    RuntimeOrchestrator r;
    Counts first = {.stop_id = 1}, second = {.stop_id = 2};
    Counts third = {.fail_start = 1, .stop_id = 3}, never = {0};
    stop_count = 0;
    runtime_orchestrator_init(&r);
    assert(runtime_orchestrator_register(&r, "first", &first, start_cb,
                                         step_cb, stop_record_cb) == 0);
    assert(runtime_orchestrator_register(&r, "second", &second, start_cb,
                                         step_cb, stop_record_cb) == 1);
    assert(runtime_orchestrator_register(&r, "third", &third, start_cb,
                                         step_cb, stop_record_cb) == 2);
    assert(runtime_orchestrator_register(&r, "never", &never, start_cb,
                                         step_cb, stop_record_cb) == 3);

    assert(runtime_orchestrator_start(&r) == -9);
    assert(r.status == RUNTIME_FAILED);
    assert(r.failed_index == 2);
    assert(r.components[2].last_error == -9);
    assert(first.starts == 1 && first.stops == 1);
    assert(second.starts == 1 && second.stops == 1);
    assert(third.starts == 1 && third.stops == 0);
    assert(never.starts == 0 && never.stops == 0);
    assert(stop_count == 2);
    assert(stop_order[0] == 2 && stop_order[1] == 1);
}

static void test_step_failure_stops_runtime(void) {
    RuntimeOrchestrator r;
    Counts c = {.fail_step = 1};
    runtime_orchestrator_init(&r);
    assert(runtime_orchestrator_register(&r, "failing", &c, start_cb,
                                         step_cb, stop_cb) == 0);
    assert(runtime_orchestrator_start(&r) == 0);
    assert(runtime_orchestrator_step(&r) == -7);
    assert(r.status == RUNTIME_FAILED);
    assert(r.failed_index == 0 && r.components[0].last_error == -7);
    assert(c.starts == 1 && c.steps == 1 && c.stops == 1);
}

int main(void) {
    RuntimeOrchestrator r;
    Counts c = {0};
    runtime_orchestrator_init(&r);
    assert(runtime_orchestrator_register(&r, "core", &c, start_cb,
                                         step_cb, stop_cb) == 0);
    assert(runtime_orchestrator_start(&r) == 0 && c.starts == 1);
    assert(runtime_orchestrator_step(&r) == 0 && c.steps == 1);
    runtime_orchestrator_stop(&r);
    assert(c.stops == 1 && r.status == RUNTIME_STOPPED);

    test_start_failure_unwinds_started_components();
    test_step_failure_stops_runtime();

    TaskExecutor e;
    task_executor_init(&e);
    uint32_t id = task_executor_submit(&e, "retry", 100, 2);
    int calls = 0;
    assert(id && task_executor_run_one(&e, 1, execute_cb, &calls) == -1);
    assert(task_executor_get(&e, id)->status == EXEC_TASK_QUEUED);
    assert(task_executor_run_one(&e, 2, execute_cb, &calls) == 0);
    assert(task_executor_get(&e, id)->status == EXEC_TASK_SUCCEEDED &&
           calls == 2);

    PermissionManager pm;
    permission_manager_init(&pm);
    assert(!permission_manager_check(&pm, PERMISSION_WRITE, "/tmp/x"));
    assert(permission_manager_set(&pm, PERMISSION_WRITE, "/tmp/x", true) == 0);
    assert(permission_manager_check(&pm, PERMISSION_WRITE, "/tmp/x"));
    SandboxPolicy sb;
    sandbox_policy_init(&sb, &pm);
    assert(sandbox_policy_authorize(&sb, PERMISSION_WRITE, "/tmp/x"));
    assert(!sandbox_policy_authorize(&sb, PERMISSION_EXECUTE, "/bin/sh"));

    HealthMonitor hm;
    health_monitor_init(&hm);
    assert(health_monitor_register(&hm, "planner", 50) == 0);
    assert(health_monitor_get(&hm, "planner")->status == HEALTH_UNKNOWN);
    assert(health_monitor_heartbeat(&hm, "planner", 100));
    assert(health_monitor_evaluate(&hm, 151) == 1);
    assert(health_monitor_get(&hm, "planner")->status == HEALTH_STALE);

    puts("runtime services tests passed");
    return 0;
}
