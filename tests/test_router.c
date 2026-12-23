#include "router.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    RouterState r;
    router_init(&r);

    /* default: no rule = denied (routing_table semantics) */
    assert(router_is_allowed(&r, "vision", "cognition", "sensory") == 0);

    /* allow rule */
    assert(router_allow(&r, "vision", "cognition", "sensory", 1, 0) == 0);
    assert(router_is_allowed(&r, "vision", "cognition", "sensory") == 1);
    assert(router_is_allowed(&r, "vision", "cognition", "motor") == 0);   /* type must match */
    assert(router_is_allowed(&r, "hearing", "cognition", "sensory") == 0);

    /* deny rule */
    assert(router_allow(&r, "hearing", "cognition", "sensory", 0, 0) == 1);
    assert(router_is_allowed(&r, "hearing", "cognition", "sensory") == 0);

    /* advisory rule never blocks, even with allowed=0 */
    assert(router_allow(&r, "evaluator", "cognition", "feedback", 0, 1) == 2);
    assert(router_is_allowed(&r, "evaluator", "cognition", "feedback") == 1);

    /* first match decides: a later allow does not override the deny */
    assert(router_allow(&r, "hearing", "cognition", "sensory", 1, 0) == 3);
    assert(router_is_allowed(&r, "hearing", "cognition", "sensory") == 0);

    /* signals: highest priority wins */
    assert(router_add_signal(&r, "vision", "cognition", 0.5f) == 0);
    assert(router_add_signal(&r, "evaluator", "cognition", 0.9f) == 1);
    const char* target = router_select(&r);
    assert(target && strcmp(target, "cognition") == 0);
    assert(r.signals[1].active == 1);   /* select does not consume */

    /* router_run consumes the highest-priority allowed signal */
    router_run(&r);
    assert(r.signals[1].active == 0);
    assert(r.routed_count == 1);
    router_run(&r);
    assert(r.signals[0].active == 0);
    assert(r.routed_count == 2);

    /* blocked signal is skipped, stays pending; allowed one routes */
    assert(router_add_signal(&r, "hearing", "cognition", 1.0f) == 2);   /* denied by rule */
    assert(router_add_signal(&r, "vision", "cognition", 0.1f) == 3);
    router_run(&r);
    assert(r.signals[3].active == 0);   /* lower-priority allowed signal routed */
    assert(r.signals[2].active == 1);   /* blocked signal still pending */
    assert(r.blocked_skips == 1);
    assert(router_select(&r) == NULL);  /* nothing selectable remains */

    /* clear drops pending signals, keeps rules */
    router_clear(&r);
    assert(r.signal_count == 0);
    assert(r.current_target[0] == '\0');
    assert(router_is_allowed(&r, "vision", "cognition", "sensory") == 1);

    /* three-way lookup: allow / explicit deny / undeclared */
    assert(router_lookup(&r, "vision", "cognition", "sensory") == 1);
    assert(router_lookup(&r, "hearing", "cognition", "sensory") == 0);
    assert(router_lookup(&r, "nobody", "nowhere", "sensory") == -1);
    assert(router_lookup(&r, "evaluator", "cognition", "feedback") == 1);  /* advisory allows */

    /* wildcard signal_type matches any type; first match still decides */
    RouterState w;
    router_init(&w);
    assert(router_allow(&w, "sensors", "working_memory", "*", 1, 0) == 0);
    assert(router_lookup(&w, "sensors", "working_memory", "MSG_NOTIFY") == 1);
    assert(router_lookup(&w, "sensors", "working_memory", "MSG_TIMER") == 1);
    assert(router_is_allowed(&w, "sensors", "working_memory", "anything") == 1);
    assert(router_allow(&w, "sensors", "working_memory", "MSG_ERROR", 0, 0) == 1);
    assert(router_lookup(&w, "sensors", "working_memory", "MSG_ERROR") == 1);  /* wildcard rule is first */

    /* route learning: refcounted, explicit policy always wins */
    RouterState learned;
    router_init(&learned);
    assert(router_learn(&learned, "lidar", "planner", "MSG_NOTIFY") == 1);
    assert(router_learn(&learned, "lidar", "planner", "MSG_NOTIFY") == 0);
    assert(router_learned_count(&learned) == 1);
    assert(router_lookup(&learned, "lidar", "planner", "MSG_NOTIFY") == 1);
    assert(router_lookup(&learned, "lidar", "planner", "MSG_ERROR") == -1);
    /* explicit deny installed after learning still wins */
    assert(router_allow(&learned, "lidar", "planner", "MSG_NOTIFY", 0, 0) >= 0);
    assert(router_lookup(&learned, "lidar", "planner", "MSG_NOTIFY") == 0);
    /* forgetting one declaration keeps the refcounted route;
     * forgetting the last removes it, explicit rule untouched */
    assert(router_forget(&learned, "lidar", "planner", "MSG_NOTIFY") == 0);
    assert(router_learned_count(&learned) == 1);
    assert(router_forget(&learned, "lidar", "planner", "MSG_NOTIFY") == 1);
    assert(router_learned_count(&learned) == 0);
    assert(router_lookup(&learned, "lidar", "planner", "MSG_NOTIFY") == 0);
    assert(router_forget(&learned, "lidar", "planner", "MSG_NOTIFY") == -1);
    assert(router_learn(&learned, "", "planner", "MSG_NOTIFY") == -1);
    assert(router_learned_count(NULL) == -1);

    /* capacity */
    RouterState big;
    router_init(&big);
    for (int i = 0; i < ROUTER_MAX_SIGNALS; i++) {
        assert(router_add_signal(&big, "a", "b", 0.1f) == i);
    }
    assert(router_add_signal(&big, "a", "b", 0.1f) == -1);

    printf("test_router: OK\n");
    return 0;
}
