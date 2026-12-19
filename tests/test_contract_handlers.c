/* Dummy-handler tranche 23: contract-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates requirement, satisfaction,
 * enforcement, or a count, and nothing is satisfied or
 * enforced by message. */
#include "dependency.h"
#include "dependencies.h"
#include "invariant.h"
#include "invariants.h"
#include "contract.h"
#include "contracts.h"
#include "port.h"

#include <assert.h>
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

static DependencyReportMsg good_dependency(void) {
    DependencyReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.source, "cognition");
    strcpy(m.target, "knowledge_graph");
    strcpy(m.reason, "typed consult");
    m.required = 1;
    m.satisfied = 0;
    return m;
}

static InvariantReportMsg good_invariant(void) {
    InvariantReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "proposed_only");
    strcpy(m.rule, "teach writes PROPOSED only");
    m.severity = 3;
    m.satisfied = 1;
    return m;
}

static ContractReportMsg good_contract(void) {
    ContractReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "handler_contract");
    strcpy(m.input, "MSG_NOTIFY payload");
    strcpy(m.output, "0 recorded, -1 rejected");
    strcpy(m.failure_mode, "state untouched");
    m.enforced = 1;
    return m;
}

static void test_dependency(void) {
    dependency_init(dependency_module_state());
    DependencyState* ds = dependency_module_state();
    assert(dependency_descriptor(ds) == NULL);
    assert(sizeof(DependencyReportMsg) <= MAX_MESSAGE_SIZE);

    DependencyReportMsg good = good_dependency();
    Message msg = notify(&good, sizeof(good));
    assert(dependency_handle_message(&msg) == 0);
    const DependencyDescriptor* d = dependency_descriptor(ds);
    assert(d && strcmp(d->source, "cognition") == 0);
    assert(strcmp(d->target, "knowledge_graph") == 0);
    assert(strcmp(d->reason, "typed consult") == 0);
    assert(d->required == 1 && d->satisfied == 0);

    /* Empty reason is unreported, recorded exactly. */
    DependencyReportMsg bare = good;
    memset(bare.reason, 0, sizeof(bare.reason));
    bare.required = 0;
    bare.satisfied = 1;
    msg = notify(&bare, sizeof(bare));
    assert(dependency_handle_message(&msg) == 0);
    d = dependency_descriptor(ds);
    assert(d && d->reason[0] == '\0');
    assert(d->required == 0 && d->satisfied == 1);

    /* Restore the good record, then malformed payloads
     * reject with state untouched. */
    msg = notify(&good, sizeof(good));
    assert(dependency_handle_message(&msg) == 0);
    DependencyReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(dependency_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(dependency_handle_message(&msg) == -1);
    assert(dependency_handle_message(NULL) == -1);

    bad = good;
    memset(bad.source, 0, sizeof(bad.source));
    msg = notify(&bad, sizeof(bad));
    assert(dependency_handle_message(&msg) == -1);

    bad = good;
    bad.target[sizeof(bad.target) - 1] = 'x'; /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(dependency_handle_message(&msg) == -1);

    bad = good;
    bad.reason[20] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(dependency_handle_message(&msg) == -1);

    bad = good;
    bad.required = 2;
    msg = notify(&bad, sizeof(bad));
    assert(dependency_handle_message(&msg) == -1);

    bad = good;
    bad.satisfied = -1;
    msg = notify(&bad, sizeof(bad));
    assert(dependency_handle_message(&msg) == -1);

    d = dependency_descriptor(ds);
    assert(d && strcmp(d->source, "cognition") == 0);
    assert(d->required == 1 && d->satisfied == 0);

    /* Explicit define invents no requirement and resets
     * stale satisfaction; over-long text is a no-op. */
    dependency_set_satisfied(ds, 1);
    dependency_define(ds, "motor", "safety", "");
    d = dependency_descriptor(ds);
    assert(d && strcmp(d->source, "motor") == 0);
    assert(d->required == 0 && d->satisfied == 0);

    char long_name[DEPENDENCY_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    dependency_define(ds, long_name, "safety", "x");
    d = dependency_descriptor(ds);
    assert(d && strcmp(d->source, "motor") == 0);
    dependency_define(ds, "", "safety", "x");
    d = dependency_descriptor(ds);
    assert(d && strcmp(d->source, "motor") == 0);

    /* Setters are exact, never coerced. */
    dependency_set_required(ds, 2);
    assert(dependency_descriptor(ds)->required == 0);
    dependency_set_required(ds, 1);
    assert(dependency_descriptor(ds)->required == 1);
    dependency_set_satisfied(ds, -1);
    assert(dependency_descriptor(ds)->satisfied == 0);

    DependencyState fresh;
    dependency_init(&fresh);
    dependency_set_required(&fresh, 1);
    assert(dependency_descriptor(&fresh) == NULL);

    for (int i = 0; i < 200; i++) dependency_run(ds);
    d = dependency_descriptor(ds);
    assert(d && d->required == 1 && d->satisfied == 0);
    dependency_init(NULL);
    dependency_run(NULL);
    dependency_cleanup(NULL);
}

static void test_dependencies(void) {
    dependencies_init(dependencies_module_state());
    DependenciesState* ds = dependencies_module_state();
    assert(dependencies_count(ds) == 0);
    assert(ds->unsatisfied_count == 0);

    DependencyReportMsg good = good_dependency();
    Message msg = notify(&good, sizeof(good));
    assert(dependencies_handle_message(&msg) == 0);
    assert(dependencies_count(ds) == 1);
    /* Required and unsatisfied: exact on append. */
    assert(ds->unsatisfied_count == 1);

    /* Duplicate pair rejects instead of replacing. */
    assert(dependencies_handle_message(&msg) == -1);
    assert(dependencies_count(ds) == 1);

    DependencyReportMsg other = good;
    memset(other.target, 0, sizeof(other.target));
    strcpy(other.target, "memory");
    other.satisfied = 1;
    msg = notify(&other, sizeof(other));
    assert(dependencies_handle_message(&msg) == 0);
    assert(dependencies_count(ds) == 2);
    assert(ds->unsatisfied_count == 1);

    /* Optional and unsatisfied does not count. */
    DependencyReportMsg optional = good;
    memset(optional.source, 0, sizeof(optional.source));
    strcpy(optional.source, "speech");
    optional.required = 0;
    msg = notify(&optional, sizeof(optional));
    assert(dependencies_handle_message(&msg) == 0);
    assert(ds->unsatisfied_count == 1);

    /* Malformed payloads reject, state untouched. */
    DependencyReportMsg bad = good;
    memset(bad.target, 0, sizeof(bad.target));
    strcpy(bad.target, "other");
    bad.required = 7;
    msg = notify(&bad, sizeof(bad));
    assert(dependencies_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(dependencies_handle_message(&msg) == -1);
    assert(dependencies_handle_message(NULL) == -1);
    assert(dependencies_count(ds) == 3);
    assert(ds->unsatisfied_count == 1);

    /* Explicit add validates the descriptor exactly. */
    DependencyDescriptor invalid;
    memset(&invalid, 0, sizeof(invalid));
    strcpy(invalid.source, "x");
    /* Empty target: invalid. */
    assert(dependencies_add(ds, &invalid) == -1);
    strcpy(invalid.target, "y");
    invalid.satisfied = 2;
    assert(dependencies_add(ds, &invalid) == -1);
    assert(dependencies_count(ds) == 3);

    /* set_satisfied is exact and keeps the count exact. */
    assert(dependencies_set_satisfied(ds, "cognition",
                                      "knowledge_graph", 2) == -1);
    assert(ds->unsatisfied_count == 1);
    assert(dependencies_set_satisfied(ds, "cognition",
                                      "knowledge_graph", 1) == 0);
    assert(ds->unsatisfied_count == 0);
    assert(dependencies_set_satisfied(ds, "cognition",
                                      "knowledge_graph", 0) == 0);
    assert(ds->unsatisfied_count == 1);
    assert(dependencies_set_satisfied(ds, "nope", "nope", 1) == -1);

    DependenciesState full;
    dependencies_init(&full);
    for (int i = 0; i < DEPENDENCIES_MAX; i++) {
        DependencyDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.source, sizeof(e.source), "src_%d", i);
        strcpy(e.target, "sink");
        e.required = 1;
        e.satisfied = 1;
        assert(dependencies_add(&full, &e) == i);
    }
    DependencyDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.source, "one_too_many");
    strcpy(extra.target, "sink");
    assert(dependencies_add(&full, &extra) == -1);
    assert(dependencies_count(&full) == DEPENDENCIES_MAX);
    assert(full.unsatisfied_count == 0);

    for (int i = 0; i < 200; i++) dependencies_run(ds);
    assert(dependencies_count(ds) == 3);
    assert(ds->unsatisfied_count == 1);
    dependencies_init(NULL);
    dependencies_run(NULL);
    dependencies_cleanup(NULL);
}

static void test_invariant(void) {
    invariant_init(invariant_module_state());
    InvariantState* is = invariant_module_state();
    assert(invariant_descriptor(is) == NULL);
    assert(sizeof(InvariantReportMsg) <= MAX_MESSAGE_SIZE);

    InvariantReportMsg good = good_invariant();
    Message msg = notify(&good, sizeof(good));
    assert(invariant_handle_message(&msg) == 0);
    const InvariantDescriptor* d = invariant_descriptor(is);
    assert(d && strcmp(d->name, "proposed_only") == 0);
    assert(strcmp(d->rule, "teach writes PROPOSED only") == 0);
    assert(d->severity == 3 && d->satisfied == 1);

    InvariantReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(invariant_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(invariant_handle_message(&msg) == -1);
    assert(invariant_handle_message(NULL) == -1);

    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(invariant_handle_message(&msg) == -1);

    bad = good;
    memset(bad.rule, 0, sizeof(bad.rule));
    msg = notify(&bad, sizeof(bad));
    assert(invariant_handle_message(&msg) == -1);

    bad = good;
    bad.rule[sizeof(bad.rule) - 1] = 'x'; /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(invariant_handle_message(&msg) == -1);

    bad = good;
    bad.name[20] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(invariant_handle_message(&msg) == -1);

    bad = good;
    bad.severity = -1;
    msg = notify(&bad, sizeof(bad));
    assert(invariant_handle_message(&msg) == -1);

    bad = good;
    bad.satisfied = 2;
    msg = notify(&bad, sizeof(bad));
    assert(invariant_handle_message(&msg) == -1);

    d = invariant_descriptor(is);
    assert(d && strcmp(d->name, "proposed_only") == 0);
    assert(d->severity == 3 && d->satisfied == 1);

    /* Explicit define invents no satisfaction; negative
     * severity and over-long text are no-ops. */
    invariant_define(is, "fail_closed", "reject malformed", 2);
    d = invariant_descriptor(is);
    assert(d && strcmp(d->name, "fail_closed") == 0);
    assert(d->severity == 2 && d->satisfied == 0);

    invariant_define(is, "bad", "rule", -1);
    assert(strcmp(invariant_descriptor(is)->name, "fail_closed") == 0);
    char long_rule[INVARIANT_RULE_MAX + 8];
    memset(long_rule, 'r', sizeof(long_rule) - 1);
    long_rule[sizeof(long_rule) - 1] = '\0';
    invariant_define(is, "bad", long_rule, 1);
    assert(strcmp(invariant_descriptor(is)->name, "fail_closed") == 0);

    invariant_set_satisfied(is, 2);
    assert(invariant_descriptor(is)->satisfied == 0);
    invariant_set_satisfied(is, 1);
    assert(invariant_descriptor(is)->satisfied == 1);

    InvariantState fresh;
    invariant_init(&fresh);
    invariant_set_satisfied(&fresh, 1);
    assert(invariant_descriptor(&fresh) == NULL);

    for (int i = 0; i < 200; i++) invariant_run(is);
    d = invariant_descriptor(is);
    assert(d && d->severity == 2 && d->satisfied == 1);
    invariant_init(NULL);
    invariant_run(NULL);
    invariant_cleanup(NULL);
}

static void test_invariants(void) {
    invariants_init(invariants_module_state());
    InvariantsState* is = invariants_module_state();
    assert(invariants_count(is) == 0);
    assert(is->broken_count == 0);

    InvariantReportMsg good = good_invariant();
    good.satisfied = 0;
    Message msg = notify(&good, sizeof(good));
    assert(invariants_handle_message(&msg) == 0);
    assert(invariants_count(is) == 1);
    assert(is->broken_count == 1);

    /* Duplicate name rejects instead of replacing. */
    assert(invariants_handle_message(&msg) == -1);
    assert(invariants_count(is) == 1);

    InvariantReportMsg other = good;
    memset(other.name, 0, sizeof(other.name));
    strcpy(other.name, "exact_counts");
    other.satisfied = 1;
    msg = notify(&other, sizeof(other));
    assert(invariants_handle_message(&msg) == 0);
    assert(invariants_count(is) == 2);
    assert(is->broken_count == 1);

    InvariantReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "third");
    bad.severity = -2;
    msg = notify(&bad, sizeof(bad));
    assert(invariants_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(invariants_handle_message(&msg) == -1);
    assert(invariants_handle_message(NULL) == -1);
    assert(invariants_count(is) == 2);
    assert(is->broken_count == 1);

    InvariantDescriptor invalid;
    memset(&invalid, 0, sizeof(invalid));
    strcpy(invalid.name, "x");
    /* Empty rule: invalid. */
    assert(invariants_add(is, &invalid) == -1);
    strcpy(invalid.rule, "y");
    invalid.satisfied = -1;
    assert(invariants_add(is, &invalid) == -1);
    assert(invariants_count(is) == 2);

    assert(invariants_set_satisfied(is, "proposed_only", 2) == -1);
    assert(is->broken_count == 1);
    assert(invariants_set_satisfied(is, "proposed_only", 1) == 0);
    assert(is->broken_count == 0);
    assert(invariants_set_satisfied(is, "proposed_only", 0) == 0);
    assert(is->broken_count == 1);
    assert(invariants_set_satisfied(is, "nope", 1) == -1);

    InvariantsState full;
    invariants_init(&full);
    for (int i = 0; i < INVARIANTS_MAX; i++) {
        InvariantDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.name, sizeof(e.name), "inv_%d", i);
        strcpy(e.rule, "holds");
        e.satisfied = 1;
        assert(invariants_add(&full, &e) == i);
    }
    InvariantDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.name, "one_too_many");
    strcpy(extra.rule, "holds");
    assert(invariants_add(&full, &extra) == -1);
    assert(invariants_count(&full) == INVARIANTS_MAX);
    assert(full.broken_count == 0);

    for (int i = 0; i < 200; i++) invariants_run(is);
    assert(invariants_count(is) == 2);
    assert(is->broken_count == 1);
    invariants_init(NULL);
    invariants_run(NULL);
    invariants_cleanup(NULL);
}

static void test_contract(void) {
    contract_init(contract_module_state());
    ContractState* cs = contract_module_state();
    assert(contract_descriptor(cs) == NULL);
    assert(sizeof(ContractReportMsg) <= MAX_MESSAGE_SIZE);

    ContractReportMsg good = good_contract();
    Message msg = notify(&good, sizeof(good));
    assert(contract_handle_message(&msg) == 0);
    const ContractDescriptor* d = contract_descriptor(cs);
    assert(d && strcmp(d->name, "handler_contract") == 0);
    assert(strcmp(d->input, "MSG_NOTIFY payload") == 0);
    assert(strcmp(d->output, "0 recorded, -1 rejected") == 0);
    assert(strcmp(d->failure_mode, "state untouched") == 0);
    assert(d->enforced == 1);

    /* Empty text fields are unreported, recorded exactly. */
    ContractReportMsg bare = good;
    memset(bare.input, 0, sizeof(bare.input));
    memset(bare.output, 0, sizeof(bare.output));
    memset(bare.failure_mode, 0, sizeof(bare.failure_mode));
    bare.enforced = 0;
    msg = notify(&bare, sizeof(bare));
    assert(contract_handle_message(&msg) == 0);
    d = contract_descriptor(cs);
    assert(d && d->input[0] == '\0' && d->output[0] == '\0');
    assert(d->failure_mode[0] == '\0' && d->enforced == 0);

    msg = notify(&good, sizeof(good));
    assert(contract_handle_message(&msg) == 0);

    ContractReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(contract_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(contract_handle_message(&msg) == -1);
    assert(contract_handle_message(NULL) == -1);

    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(contract_handle_message(&msg) == -1);

    bad = good;
    bad.input[sizeof(bad.input) - 1] = 'x'; /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(contract_handle_message(&msg) == -1);

    bad = good;
    bad.output[30] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(contract_handle_message(&msg) == -1);

    bad = good;
    bad.enforced = 2;
    msg = notify(&bad, sizeof(bad));
    assert(contract_handle_message(&msg) == -1);

    d = contract_descriptor(cs);
    assert(d && strcmp(d->name, "handler_contract") == 0);
    assert(d->enforced == 1);

    /* Explicit define resets enforcement; longer text than
     * the message bound remains recordable exactly, and
     * over-long text is a no-op. */
    char long_text[CONTRACT_TEXT_MAX - 1];
    memset(long_text, 't', sizeof(long_text) - 1);
    long_text[sizeof(long_text) - 1] = '\0';
    contract_define(cs, "wide", long_text, "", "");
    d = contract_descriptor(cs);
    assert(d && strcmp(d->name, "wide") == 0);
    assert(strcmp(d->input, long_text) == 0);
    assert(d->enforced == 0);

    char too_long[CONTRACT_TEXT_MAX + 8];
    memset(too_long, 't', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';
    contract_define(cs, "bad", too_long, "", "");
    assert(strcmp(contract_descriptor(cs)->name, "wide") == 0);
    contract_define(cs, "", "in", "out", "fail");
    assert(strcmp(contract_descriptor(cs)->name, "wide") == 0);

    contract_set_enforced(cs, 2);
    assert(contract_descriptor(cs)->enforced == 0);
    contract_set_enforced(cs, 1);
    assert(contract_descriptor(cs)->enforced == 1);

    ContractState fresh;
    contract_init(&fresh);
    contract_set_enforced(&fresh, 1);
    assert(contract_descriptor(&fresh) == NULL);

    for (int i = 0; i < 200; i++) contract_run(cs);
    d = contract_descriptor(cs);
    assert(d && strcmp(d->name, "wide") == 0 && d->enforced == 1);
    contract_init(NULL);
    contract_run(NULL);
    contract_cleanup(NULL);
}

static void test_contracts(void) {
    contracts_init(contracts_module_state());
    ContractsState* cs = contracts_module_state();
    assert(contracts_count(cs) == 0);
    assert(cs->enforced_count == 0);
    assert(contracts_find(cs, "handler_contract") == NULL);

    ContractReportMsg good = good_contract();
    Message msg = notify(&good, sizeof(good));
    assert(contracts_handle_message(&msg) == 0);
    assert(contracts_count(cs) == 1);
    assert(cs->enforced_count == 1);
    const ContractDescriptor* found = contracts_find(cs, "handler_contract");
    assert(found && found->enforced == 1);

    /* Duplicate name rejects instead of replacing. */
    ContractReportMsg dup = good;
    dup.enforced = 0;
    msg = notify(&dup, sizeof(dup));
    assert(contracts_handle_message(&msg) == -1);
    assert(contracts_count(cs) == 1);
    assert(contracts_find(cs, "handler_contract")->enforced == 1);
    assert(cs->enforced_count == 1);

    ContractReportMsg other = good;
    memset(other.name, 0, sizeof(other.name));
    strcpy(other.name, "second");
    other.enforced = 0;
    msg = notify(&other, sizeof(other));
    assert(contracts_handle_message(&msg) == 0);
    assert(contracts_count(cs) == 2);
    assert(cs->enforced_count == 1);

    ContractReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "third");
    bad.enforced = -1;
    msg = notify(&bad, sizeof(bad));
    assert(contracts_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(contracts_handle_message(&msg) == -1);
    assert(contracts_handle_message(NULL) == -1);
    assert(contracts_count(cs) == 2);
    assert(cs->enforced_count == 1);

    ContractDescriptor invalid;
    memset(&invalid, 0, sizeof(invalid));
    /* Empty name: invalid. */
    assert(contracts_add(cs, &invalid) == -1);
    strcpy(invalid.name, "x");
    invalid.enforced = 3;
    assert(contracts_add(cs, &invalid) == -1);
    assert(contracts_count(cs) == 2);

    assert(contracts_set_enforced(cs, "second", 2) == -1);
    assert(cs->enforced_count == 1);
    assert(contracts_set_enforced(cs, "second", 1) == 0);
    assert(cs->enforced_count == 2);
    assert(contracts_set_enforced(cs, "second", 0) == 0);
    assert(cs->enforced_count == 1);
    assert(contracts_set_enforced(cs, "nope", 1) == -1);
    assert(contracts_find(cs, "nope") == NULL);

    ContractsState full;
    contracts_init(&full);
    for (int i = 0; i < CONTRACTS_MAX; i++) {
        ContractDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.name, sizeof(e.name), "contract_%d", i);
        e.enforced = 1;
        assert(contracts_add(&full, &e) == i);
    }
    ContractDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.name, "one_too_many");
    assert(contracts_add(&full, &extra) == -1);
    assert(contracts_count(&full) == CONTRACTS_MAX);
    assert(full.enforced_count == CONTRACTS_MAX);

    for (int i = 0; i < 200; i++) contracts_run(cs);
    assert(contracts_count(cs) == 2);
    assert(cs->enforced_count == 1);
    contracts_init(NULL);
    contracts_run(NULL);
    contracts_cleanup(NULL);
}

int main(void) {
    test_dependency();
    test_dependencies();
    test_invariant();
    test_invariants();
    test_contract();
    test_contracts();
    printf("contract handler tests passed\n");
    return 0;
}
