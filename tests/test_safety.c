#include "safety.h"
#include "cognition.h"

#include <assert.h>
#include <string.h>

void module_create(Module* module, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module;
    (void)name;
    (void)state;
    (void)init;
    (void)run;
    (void)cleanup;
}

int main(void) {
    SafetyState state;
    safety_init(NULL);
    safety_init(&state);

    assert(state.enabled);
    assert(!safety_check(NULL, "network"));
    assert(!safety_check(&state, NULL));
    assert(!safety_check(&state, ""));

    assert(!safety_check(&state, "self_modify"));
    assert(!safety_check(&state, "network"));
    assert(!safety_check(&state, "file_write"));
    assert(safety_check(&state, "read"));

    state.allow_self_modification = true;
    state.allow_network_access = true;
    state.allow_file_write = true;
    assert(safety_check(&state, "self_modify"));
    assert(safety_check(&state, "network"));
    assert(safety_check(&state, "file_write"));

    state.changes_this_cycle = 5;
    assert(!safety_check(&state, "read"));
    state.enabled = false;
    assert(safety_check(&state, "network"));

    state.enabled = true;
    Cognition cognition;
    memset(&cognition, 0, sizeof(cognition));
    cognition.curiosity_level = 1.0f;
    cognition.learning_rate = 0.9f;
    cognition.relation_count = 100;
    cognition.concept_count = 100;
    cognition.hypo_count = 100;
    safety_enforce_cognition(&state, &cognition);
    assert(cognition.curiosity_level == state.max_curiosity);
    assert(cognition.learning_rate == state.max_learning_rate);
    assert(cognition.relation_count == state.max_relations);
    assert(cognition.concept_count == state.max_concepts);
    assert(cognition.hypo_count == state.max_hypotheses);
    return 0;
}
