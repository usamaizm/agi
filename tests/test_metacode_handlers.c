/* Dummy-handler tranche 38: metacode-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a rule, program, population,
 * adaptation, test result, or node, and nothing is
 * modified, compiled, run, evolved, tuned, or fired by
 * message. */
#include "metaprogramming.h"
#include "programming.h"
#include "evolve.h"
#include "adapt.h"
#include "test.h"
#include "void.h"
#include "port.h"

#include <assert.h>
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

static void test_metaprogramming(void) {
    assert(sizeof(MetaprogrammingReportMsg) <= MAX_MESSAGE_SIZE);
    MetaProgrammingState* m = metapgm_module_state();
    metapgm_init(m);
    metapgm_init(NULL);
    assert(m->rule_count == 0 && m->total_modifications == 0);
    assert(m->adaptation_rate == -1.0f);
    assert(m->learning_rate == -1.0f);
    assert(!m->auto_reflect_enabled && m->last_reflection == 0);
    assert(metapgm_evaluate_rules(NULL) == -1);

    MetaprogrammingReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "tighten");
    good.type = RULE_TYPE_CHANGE_THRESHOLD;
    good.condition = 0.25f;
    good.strength = 1.5f;
    good.active = 1;
    good.trigger_count = 10;
    good.success_count = 6;
    good.failure_count = 3;
    good.total_modifications = 12;
    good.successful_modifications = 7;
    good.adaptation_rate = 0.5f;
    good.learning_rate = 0.2f;
    good.auto_reflect_enabled = 1;
    good.reflection_interval = 90;
    reject_all_types(metaprogramming_handle_message, &good,
                     sizeof(good));
    assert(m->rule_count == 0);
    Message msg = notify(&good, sizeof(good));
    assert(metaprogramming_handle_message(&msg) == 0);
    assert(m->rule_count == 1);
    assert(strcmp(m->rules[0].name, "tighten") == 0);
    assert(m->rules[0].type == RULE_TYPE_CHANGE_THRESHOLD);
    assert(m->rules[0].condition == 0.25f);
    assert(m->rules[0].strength == 1.5f && m->rules[0].active);
    assert(m->rules[0].trigger_count == 10);
    assert(m->rules[0].success_count == 6);
    assert(m->rules[0].failure_count == 3);
    assert(m->total_modifications == 12);
    assert(m->successful_modifications == 7);
    assert(m->adaptation_rate == 0.5f && m->learning_rate == 0.2f);
    assert(m->auto_reflect_enabled && m->reflection_interval == 90);
    assert(m->last_reflection == 0);

    /* Duplicate, incoherent counts, bad type/flags/rates,
     * and non-zero padding reject untouched. */
    assert(metaprogramming_handle_message(&msg) == -1);
    MetaprogrammingReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.success_count = 8; /* 8 + 3 > 10 triggers */
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.type = 7;
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.strength = -1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.condition = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.successful_modifications = 13;
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.adaptation_rate = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.name[10] = 'x'; /* past the NUL: not zero-padded */
    msg = notify(&bad, sizeof(bad));
    assert(metaprogramming_handle_message(&msg) == -1);
    assert(m->rule_count == 1 && m->total_modifications == 12);

    /* Totals-only report; rule fields must be empty. */
    MetaprogrammingReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.total_modifications = 20;
    totals.successful_modifications = 20;
    totals.adaptation_rate = -1.0f;
    totals.learning_rate = -1.0f;
    msg = notify(&totals, sizeof(totals));
    assert(metaprogramming_handle_message(&msg) == 0);
    assert(m->rule_count == 1 && m->total_modifications == 20);
    assert(m->adaptation_rate == -1.0f);
    totals.active = 1;
    msg = notify(&totals, sizeof(totals));
    assert(metaprogramming_handle_message(&msg) == -1);

    /* Explicit APIs: exact add, no truncation/duplicates,
     * refused application and code writing. */
    assert(metapgm_add_rule(m, "loosen", RULE_TYPE_REWRITE,
                            0.0f, 0.5f) == 0);
    assert(m->rule_count == 2 && m->rules[1].active);
    assert(metapgm_add_rule(m, "loosen", RULE_TYPE_REWRITE,
                            0.0f, 0.5f) == -1);
    assert(metapgm_add_rule(m, "a-name-that-is-too-long-x",
                            RULE_TYPE_REWRITE, 0.0f, 0.5f) == -1);
    assert(metapgm_add_rule(m, "bad", (RuleType)9, 0.0f,
                            0.5f) == -1);
    assert(metapgm_evaluate_rules(m) == 2);
    assert(metapgm_disable_rule(m, "loosen") == 0);
    assert(metapgm_evaluate_rules(m) == 1);
    assert(metapgm_enable_rule(m, "missing") == -1);
    int target = 0;
    assert(metapgm_apply_rule(m, "tighten", &target) == -1);
    assert(m->total_modifications == 20);
    assert(m->rules[0].trigger_count == 10);
    assert(metapgm_write_code(m, "tighten", "x") == -1);
    assert(metapgm_remove_rule(m, "loosen") == 0);
    assert(m->rule_count == 1 && m->rules[1].name[0] == '\0');
    assert(metapgm_remove_rule(m, "loosen") == -1);

    for (int i = 0; i < 200; i++) metapgm_run(m);
    assert(m->rule_count == 1 && m->total_modifications == 20);
    assert(m->rules[0].strength == 1.5f);
    metapgm_run(NULL);
    metapgm_cleanup(NULL);
}

static void test_programming(void) {
    assert(sizeof(ProgrammingReportMsg) <= MAX_MESSAGE_SIZE);
    ProgrammingState* p = programming_module_state();
    programming_init(p);
    programming_init(NULL);
    assert(p->program_count == 0 && p->active_program == -1);
    assert(isnan(programming_get_variable(p, "missing")));
    assert(isnan(programming_get_variable(NULL, "x")));

    ProgrammingReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "reported");
    good.language = LANG_C;
    good.code_lines = 5;
    good.compiled = 1;
    good.running = 0;
    good.execution_count = 3;
    good.total_execution_errors = 1;
    good.successful_executions = 2;
    reject_all_types(programming_handle_message, &good,
                     sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(programming_handle_message(&msg) == 0);
    assert(p->program_count == 1 && p->active_program == -1);
    assert(strcmp(p->programs[0].name, "reported") == 0);
    assert(p->programs[0].language == LANG_C);
    assert(p->programs[0].code_lines == 5);
    assert(p->programs[0].code[0][0] == '\0'); /* unreported */
    assert(p->programs[0].compiled && !p->programs[0].running);
    assert(p->programs[0].execution_count == 3);
    assert(p->programs[0].created_at == 0);
    assert(p->total_execution_errors == 1);
    assert(p->successful_executions == 2);

    assert(programming_handle_message(&msg) == -1); /* duplicate */
    ProgrammingReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.language = 9;
    msg = notify(&bad, sizeof(bad));
    assert(programming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.compiled = 0;
    bad.running = 1; /* running implies compiled */
    msg = notify(&bad, sizeof(bad));
    assert(programming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.code_lines = MAX_CODE_LINES + 1;
    msg = notify(&bad, sizeof(bad));
    assert(programming_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.name[12] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(programming_handle_message(&msg) == -1);
    assert(p->program_count == 1);

    ProgrammingReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.total_execution_errors = 4;
    totals.successful_executions = 9;
    msg = notify(&totals, sizeof(totals));
    assert(programming_handle_message(&msg) == 0);
    assert(p->program_count == 1 && p->successful_executions == 9);
    totals.language = LANG_C;
    msg = notify(&totals, sizeof(totals));
    assert(programming_handle_message(&msg) == -1);

    /* Explicit APIs. */
    int idx = programming_create_program(p, "local", LANG_PYTHON);
    assert(idx == 1 && p->active_program == 1);
    assert(programming_create_program(p, "local", LANG_C) == -1);
    assert(programming_create_program(
               p, "a-program-name-that-is-too-long-xx", LANG_C) == -1);
    assert(programming_create_program(p, "x",
                                      (ProgrammingLanguage)9) == -1);
    assert(programming_add_code_line(p, "print(1)") == 0);
    char long_line[80];
    memset(long_line, 'a', sizeof(long_line) - 1);
    long_line[sizeof(long_line) - 1] = '\0';
    assert(programming_add_code_line(p, long_line) == -1);
    assert(p->programs[1].code_lines == 1);
    assert(programming_compile(p, idx) == -1);
    assert(!p->programs[1].compiled);
    assert(p->total_execution_errors == 4);
    assert(programming_run_program(p, idx) == -1);
    assert(p->programs[1].execution_count == 0);
    assert(p->successful_executions == 9);
    assert(programming_stop_program(p, 0) == 0);
    assert(programming_stop_program(p, 99) == -1);
    assert(programming_set_variable(p, "answer", "float",
                                    42.0f) == 0);
    assert(programming_get_variable(p, "answer") == 42.0f);
    assert(programming_set_variable(p, "answer", "float",
                                    NAN) == -1);
    assert(programming_get_variable(p, "answer") == 42.0f);
    const char* params[] = {"x", "y"};
    assert(programming_define_function(p, "add", params, 2) == 0);
    assert(programming_define_function(p, "add", params, 2) == -1);
    assert(programming_define_function(p, "many", params, 9) == -1);
    const char* bad_params[] = {NULL};
    assert(programming_define_function(p, "bad", bad_params,
                                       1) == -1);

    for (int i = 0; i < 200; i++) programming_run(p);
    assert(p->programs[0].execution_count == 3);
    assert(p->successful_executions == 9);
    programming_run(NULL);
    programming_cleanup(NULL);
}

static void test_evolve(void) {
    assert(sizeof(EvolveReportMsg) <= MAX_MESSAGE_SIZE);
    EvolveState* e = evolve_module_state();
    evolve_init(e);
    evolve_init(NULL);
    assert(e->population_size == 0 && e->generation == 0);
    assert(e->mutation_rate == -1.0f);
    assert(e->crossover_rate == -1.0f);
    assert(e->avg_fitness == -1.0f);
    assert(e->best_fitness_ever == -1.0f);
    assert(!e->self_evolve_enabled);
    assert(evolve_get_best(e) == NULL);
    assert(evolve_get_current(e) == NULL);

    EvolveReportMsg good;
    memset(&good, 0, sizeof(good));
    good.population_size = POPULATION_SIZE;
    good.mutation_rate = 0.4f;
    good.crossover_rate = 0.7f;
    good.generation = 3;
    good.total_evaluations = 24;
    good.avg_fitness = 0.5f;
    good.best_fitness_ever = 0.9f;
    good.stagnant_generations = 1;
    good.self_evolve_enabled = 0;
    good.evolve_interval = 10;
    reject_all_types(evolve_handle_message, &good, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(evolve_handle_message(&msg) == 0);
    assert(e->population_size == POPULATION_SIZE);
    assert(e->mutation_rate == 0.4f && e->crossover_rate == 0.7f);
    assert(e->generation == 3 && e->total_evaluations == 24);
    assert(e->avg_fitness == 0.5f && e->best_fitness_ever == 0.9f);
    assert(e->population[0].fitness == 0.0f); /* unreported */
    assert(e->population[0].genes[0] == 0.0f);

    EvolveReportMsg bad = good;
    bad.self_evolve_enabled = 1;
    msg = notify(&bad, sizeof(bad));
    assert(evolve_handle_message(&msg) == -1);
    bad = good;
    bad.population_size = POPULATION_SIZE + 1;
    msg = notify(&bad, sizeof(bad));
    assert(evolve_handle_message(&msg) == -1);
    bad = good;
    bad.mutation_rate = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(evolve_handle_message(&msg) == -1);
    bad = good;
    bad.avg_fitness = 0.95f; /* above best ever */
    msg = notify(&bad, sizeof(bad));
    assert(evolve_handle_message(&msg) == -1);
    bad = good;
    bad.generation = -1;
    msg = notify(&bad, sizeof(bad));
    assert(evolve_handle_message(&msg) == -1);
    assert(e->generation == 3 && !e->self_evolve_enabled);

    /* Explicit evaluation records exactly, never clamps. */
    evolve_evaluate(e, 0, 0.25f);
    assert(e->population[0].fitness == 0.25f);
    assert(e->total_evaluations == 25);
    assert(e->best_fitness_ever == 0.9f);
    evolve_evaluate(e, 1, 1.5f);
    assert(e->population[1].fitness == 0.0f);
    assert(e->total_evaluations == 25);
    evolve_evaluate(e, 99, 0.5f);
    assert(e->total_evaluations == 25);
    evolve_enable_self_evolution(e, true);
    assert(!e->self_evolve_enabled);
    assert(evolve_get_current(e) != NULL);

    for (int i = 0; i < 200; i++) evolve_run(e);
    assert(e->generation == 3 && e->total_evaluations == 25);
    evolve_run(NULL);
    evolve_cleanup(NULL);
}

static void test_adapt(void) {
    assert(sizeof(AdaptReportMsg) <= MAX_MESSAGE_SIZE);
    AdaptState* a = adapt_module_state();
    adapt_init(a);
    adapt_init(NULL);
    assert(a->adaptation_count == 0 && a->failed_attempts == 0);
    assert(a->learning_rate == -1.0f);
    assert(a->adaptation_rate == -1.0f);
    assert(a->success_rate == -1.0f);
    assert(a->convergence_threshold == -1.0f);
    assert(adapt_get_learning_rate(a) == -1.0f);
    assert(adapt_get_learning_rate(NULL) == -1.0f);

    AdaptReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.parameter, "threshold");
    good.old_value = 0.5f;
    good.new_value = 0.6f;
    good.improvement = 0.1f;
    good.timestamp = 1700000000;
    good.learning_rate = 0.1f;
    good.adaptation_rate = 0.05f;
    good.success_rate = 0.75f;
    good.failed_attempts = 2;
    good.convergence_threshold = 0.01f;
    reject_all_types(adapt_handle_message, &good, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(adapt_handle_message(&msg) == 0);
    assert(a->adaptation_count == 1);
    assert(strcmp(a->adaptations[0].parameter, "threshold") == 0);
    assert(a->adaptations[0].old_value == 0.5f);
    assert(a->adaptations[0].new_value == 0.6f);
    assert(a->adaptations[0].improvement == 0.1f);
    assert(a->adaptations[0].timestamp == 1700000000);
    assert(a->learning_rate == 0.1f && a->success_rate == 0.75f);
    assert(a->failed_attempts == 2);
    assert(a->last_adaptation == 1700000000);

    AdaptReportMsg bad = good;
    bad.learning_rate = 2.0f;
    msg = notify(&bad, sizeof(bad));
    assert(adapt_handle_message(&msg) == -1);
    bad = good;
    bad.success_rate = -0.5f;
    msg = notify(&bad, sizeof(bad));
    assert(adapt_handle_message(&msg) == -1);
    bad = good;
    bad.improvement = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(adapt_handle_message(&msg) == -1);
    bad = good;
    bad.timestamp = -1;
    msg = notify(&bad, sizeof(bad));
    assert(adapt_handle_message(&msg) == -1);
    bad = good;
    bad.parameter[15] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(adapt_handle_message(&msg) == -1);
    assert(a->adaptation_count == 1 && a->failed_attempts == 2);

    AdaptReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.learning_rate = -1.0f;
    totals.adaptation_rate = -1.0f;
    totals.success_rate = -1.0f;
    totals.failed_attempts = 5;
    totals.convergence_threshold = -1.0f;
    msg = notify(&totals, sizeof(totals));
    assert(adapt_handle_message(&msg) == 0);
    assert(a->adaptation_count == 1 && a->failed_attempts == 5);
    assert(a->learning_rate == -1.0f);
    totals.improvement = 1.0f;
    msg = notify(&totals, sizeof(totals));
    assert(adapt_handle_message(&msg) == -1);

    /* Explicit record counts failures exactly and derives
     * no success rate; auto-tune is refused. */
    adapt_record(a, "rate", 1.0f, 0.9f, -0.1f);
    assert(a->adaptation_count == 2 && a->failed_attempts == 6);
    assert(a->success_rate == -1.0f);
    adapt_record(a, "a-parameter-name-that-is-too-long-x",
                 0.0f, 1.0f, 1.0f);
    assert(a->adaptation_count == 2);
    assert(adapt_auto_tune(a, "rate", 0.0f, 1.0f) == -1);
    assert(a->adaptation_count == 2);
    adapt_adjust_learning_rate(a, 1.0f);
    assert(a->learning_rate == -1.0f); /* stays unreported */
    a->learning_rate = 0.1f;
    adapt_adjust_learning_rate(a, 1.0f);
    assert(a->learning_rate > 0.1f);
    adapt_adjust_learning_rate(a, 2.0f);
    float before = a->learning_rate;
    adapt_adjust_learning_rate(a, NAN);
    assert(a->learning_rate == before);

    for (int i = 0; i < 200; i++) adapt_run(a);
    assert(a->adaptation_count == 2 && a->failed_attempts == 6);
    adapt_run(NULL);
    adapt_cleanup(NULL);
}

static int passing_test(void) { return 0; }
static int failing_test(void) { return 1; }

static void test_test(void) {
    assert(sizeof(TestReportMsg) <= MAX_MESSAGE_SIZE);
    TestState* ts = test_module_state();
    test_init(ts);
    test_init(NULL);
    assert(ts->test_count == 0 && ts->passed == 0);
    assert(ts->failed == 0 && ts->skipped == 0);
    assert(test_run_all(NULL) == -1);

    TestReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "reported_case");
    good.passed = 1;
    good.duration_ms = 12;
    good.passed_total = 3;
    good.failed_total = 1;
    good.skipped_total = 2;
    strcpy(good.current_suite, "smoke");
    reject_all_types(test_handle_message, &good, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(test_handle_message(&msg) == 0);
    assert(ts->test_count == 1);
    assert(strcmp(ts->tests[0].name, "reported_case") == 0);
    assert(ts->tests[0].fn == NULL); /* not callable */
    assert(ts->tests[0].passed && ts->tests[0].duration_ms == 12);
    assert(ts->passed == 3 && ts->failed == 1 && ts->skipped == 2);
    assert(strcmp(ts->current_suite, "smoke") == 0);

    assert(test_handle_message(&msg) == -1); /* duplicate */
    TestReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.passed = 2;
    msg = notify(&bad, sizeof(bad));
    assert(test_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.duration_ms = -1;
    msg = notify(&bad, sizeof(bad));
    assert(test_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.name[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(test_handle_message(&msg) == -1);
    assert(ts->test_count == 1 && ts->passed == 3);

    /* Reported-only entries are skipped, never claimed. */
    assert(test_run_all(ts) == 0);
    assert(ts->passed == 0 && ts->failed == 0 && ts->skipped == 1);
    /* Registering completes the reported entry exactly. */
    assert(test_register(ts, "reported_case", passing_test) == 0);
    assert(test_register(ts, "reported_case", passing_test) == -1);
    assert(test_register(ts, "failing_case", failing_test) == 0);
    assert(test_register(ts, "no_fn", NULL) == -1);
    assert(test_run_all(ts) == 1);
    assert(ts->passed == 1 && ts->failed == 1 && ts->skipped == 0);
    assert(test_run_suite(ts, "reported") == 0);
    assert(ts->passed == 1 && ts->failed == 0);
    assert(test_run_suite(ts, "") == -1);
    assert(test_assert(ts, 1, "ok") == 0);
    assert(test_assert(ts, 0, "bad") == -1);
    assert(ts->failed == 1);
    test_report(ts);
    test_report(NULL);

    TestReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.passed_total = 7;
    totals.failed_total = 8;
    totals.skipped_total = 9;
    msg = notify(&totals, sizeof(totals));
    assert(test_handle_message(&msg) == 0);
    assert(ts->test_count == 2 && ts->passed == 7);
    assert(ts->current_suite[0] == '\0');
    totals.passed = 1;
    msg = notify(&totals, sizeof(totals));
    assert(test_handle_message(&msg) == -1);

    for (int i = 0; i < 200; i++) test_run(ts);
    assert(ts->passed == 7 && ts->failed == 8);
    test_run(NULL);
    test_cleanup(NULL);
}

static void test_void(void) {
    assert(sizeof(VoidReportMsg) <= MAX_MESSAGE_SIZE);
    VoidState* v = void_module_state();
    void_init(v);
    void_init(NULL);
    assert(v->node_count == 0 && v->connection_count == 0);
    assert(v->global_inhibition == -1.0f);
    assert(v->excitation_threshold == -1.0f);

    VoidReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.label, "alpha");
    good.activation = 0.5f;
    good.last_fired = 1700000000;
    good.global_inhibition = 0.1f;
    good.excitation_threshold = 0.5f;
    reject_all_types(void_handle_message, &good, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(void_handle_message(&msg) == 0);
    assert(v->node_count == 1 && v->connection_count == 0);
    assert(strcmp(v->nodes[0].label, "alpha") == 0);
    assert(v->nodes[0].activation == 0.5f);
    assert(v->nodes[0].last_fired == 1700000000);
    assert(v->global_inhibition == 0.1f);
    assert(v->excitation_threshold == 0.5f);

    assert(void_handle_message(&msg) == -1); /* duplicate */
    VoidReportMsg bad = good;
    strcpy(bad.label, "beta");
    bad.activation = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(void_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.label, "beta");
    bad.global_inhibition = 2.0f;
    msg = notify(&bad, sizeof(bad));
    assert(void_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.label, "beta");
    bad.last_fired = -1;
    msg = notify(&bad, sizeof(bad));
    assert(void_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.label, "beta");
    bad.label[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(void_handle_message(&msg) == -1);
    assert(v->node_count == 1);

    VoidReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.global_inhibition = -1.0f;
    totals.excitation_threshold = -1.0f;
    msg = notify(&totals, sizeof(totals));
    assert(void_handle_message(&msg) == 0);
    assert(v->node_count == 1 && v->global_inhibition == -1.0f);
    totals.activation = 0.5f;
    msg = notify(&totals, sizeof(totals));
    assert(void_handle_message(&msg) == -1);

    /* Explicit APIs. */
    int beta = void_add_node(v, "beta");
    assert(beta == 1);
    assert(v->nodes[1].activation == 0.0f);
    assert(v->nodes[1].last_fired == 0); /* unfired */
    assert(void_add_node(v, "beta") == -1);
    assert(void_add_node(v, "a-label-that-is-too-long-to-fit-x")
           == -1);
    assert(void_connect(v, 0, 1, 0.25f) == 0);
    assert(void_connect(v, 0, 1, 0.25f) == -1);
    assert(void_connect(v, 0, 99, 0.25f) == -1);
    assert(void_connect(v, 1, 0, NAN) == -1);
    void_fire(v, 0);
    assert(v->nodes[0].activation == 1.0f);
    assert(v->nodes[0].last_fired > 1700000000);
    assert(v->nodes[1].activation == 0.25f);
    void_fire(v, 99);
    void_inhibit(v, 0.3f);
    assert(v->global_inhibition == 0.3f);
    void_inhibit(v, 2.0f);
    assert(v->global_inhibition == 0.3f);

    float activation = v->nodes[1].activation;
    for (int i = 0; i < 200; i++) void_run(v);
    assert(v->nodes[1].activation == activation);
    void_run(NULL);
    void_cleanup(NULL);
}

int main(void) {
    test_metaprogramming();
    test_programming();
    test_evolve();
    test_adapt();
    test_test();
    test_void();
    printf("test_metacode_handlers: all assertions passed\n");
    return 0;
}
