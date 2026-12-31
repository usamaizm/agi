#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "production_callers.h"
#include "knowledge_graph.h"
#include "event_bus.h"
#include "learning_persistence.h"

/* Link stubs, as in test_production_callers. */
const char* const module_port_names[] = {"alpha", "beta"};
/* node_bus linked for real: production_callers publishes
 * semantic TX frames through it. */
EventBusState* event_bus_module_state(void) { return NULL; }
int event_bus_publish(EventBusState* bus, EventBusType type,
                      const char* source, const char* payload) {
    (void)bus; (void)type; (void)source; (void)payload;
    return -1;
}
int learning_snapshot_read(LearningState* l, curiosity_state* curiosity,
                           MetacognitionState* meta,
                           const char* path) {
    (void)l; (void)curiosity; (void)meta; (void)path;
    return -1;
}

int main(void) {
    ProductionCallersExperimentReport rep;
    /* Invalid inputs fail closed. */
    assert(production_callers_run_active_experiment(
               "a", "is", "b", "102", &rep) != 0);
    assert(production_callers_run_active_experiment(
               "a", "is", "b", "", &rep) != 0);
    assert(production_callers_run_active_experiment(
               NULL, "is", "b", "1", &rep) != 0);
    assert(production_callers_run_active_experiment(
               "a", "is", "b", "1", NULL) != 0);

    /* Strong support: supported, PROPOSED assertion written. */
    assert(production_callers_run_active_experiment(
               "water", "boils_at", "100c",
               "11111111111111111111", &rep) == 0);
    assert(rep.verdict == EXPERIMENT_RUNNER_SUPPORTED);
    assert(rep.trials == 20 && rep.successes == 20);
    assert(rep.abstained == 0 && rep.assertion_id != 0);
    assert(rep.posterior > 0.9f && rep.wilson_low >= 0.5f);
    assert(rep.belief_after > 0.5f);
    Assertion stored;
    assert(kg_assert_get(rep.assertion_id, &stored) == 0);
    assert(stored.status == ASSERT_PROPOSED);

    /* Mixed outcomes: inconclusive abstention, no assertion. */
    assert(production_callers_run_active_experiment(
               "coin", "lands", "heads", "1010", &rep) == 0);
    assert(rep.verdict == EXPERIMENT_RUNNER_INCONCLUSIVE);
    assert(rep.abstained == 1 && rep.assertion_id == 0);

    /* Strong refutation: NOT twin proposed, belief drops. */
    assert(production_callers_run_active_experiment(
               "ice", "melts_at", "0c",
               "00000000000000000000", &rep) == 0);
    assert(rep.verdict == EXPERIMENT_RUNNER_REFUTED);
    assert(rep.assertion_id != 0 && rep.belief_after < 0.5f);
    assert(kg_assert_get(rep.assertion_id, &stored) == 0);
    assert(stored.status == ASSERT_PROPOSED);
    assert(strncmp(stored.predicate, "NOT ", 4) == 0);

    printf("test_active_experiment: OK\n");
    return 0;
}
