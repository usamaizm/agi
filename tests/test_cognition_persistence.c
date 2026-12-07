#include "cognition_persistence.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    Cognition source, restored, before;
    memset(&source, 0, sizeof source);
    source.curiosity_level = 0.73f;
    source.learning_rate = 0.12f;
    source.prediction_accuracy = 0.91f;
    source.appreciation = 0.82f;
    source.cycles = 42;
    source.concept_count = 1;
    strcpy(source.concepts[0].name, "gravity");
    source.concepts[0].type = PERCEPT_OBJECT;
    source.concepts[0].activation = 0.875f;
    source.concepts[0].last_observed = 37;
    source.relation_count = 1;
    strcpy(source.relations[0].from, "mass");
    strcpy(source.relations[0].to, "gravity");
    strcpy(source.relations[0].type, "causal");
    source.relations[0].strength = 0.66f;
    source.relations[0].observed = 4;
    source.hypo_count = 1;
    strcpy(source.hypotheses[0].hypothesis, "mass causes gravity");
    source.hypotheses[0].confidence = 0.8f;
    source.goal_count = 1;
    strcpy(source.goals[0].goal_text, "learn physics");
    source.goals[0].priority = 0.9f;
    source.goals[0].active = 1;
    source.plan_count = 1;
    source.plans[0].step_count = 1;
    strcpy(source.plans[0].steps[0].step_text, "observe");
    source.plans[0].steps[0].value = 0.5f;
    source.behavior_count = 1;
    strcpy(source.behaviors[0].action, "explore");
    source.behaviors[0].utility = 0.7f;
    source.profile_total_us = 123456;

    assert(cognition_save(&source, "test-cognition.dat") == 0);
    memset(&restored, 0xA5, sizeof restored);
    assert(cognition_load(&restored, "test-cognition.dat") == 0);
    assert(restored.concept_count == 1);
    assert(strcmp(restored.concepts[0].name, "gravity") == 0);
    assert(restored.concepts[0].last_observed == 37);
    assert(restored.relation_count == 1);
    assert(strcmp(restored.relations[0].type, "causal") == 0);
    assert(restored.hypo_count == 1);
    assert(strcmp(restored.hypotheses[0].hypothesis, "mass causes gravity") == 0);
    assert(restored.goal_count == 1 && restored.goals[0].active == 1);
    assert(restored.plan_count == 1 && restored.plans[0].step_count == 1);
    assert(strcmp(restored.plans[0].steps[0].step_text, "observe") == 0);
    assert(restored.behavior_count == 1);
    assert(restored.cycles == 42);
    assert(restored.profile_total_us == 123456);
    assert(restored.curiosity_level > 0.72f && restored.curiosity_level < 0.74f);

    before = restored;
    FILE *f = fopen("test-cognition.dat", "r+b");
    assert(f != NULL);
    assert(fseek(f, 22, SEEK_SET) == 0);
    int ch = fgetc(f);
    assert(ch != EOF);
    assert(fseek(f, 22, SEEK_SET) == 0);
    assert(fputc(ch ^ 0x40, f) != EOF);
    assert(fclose(f) == 0);
    assert(cognition_load(&restored, "test-cognition.dat") == -1);
    assert(memcmp(&restored, &before, sizeof restored) == 0);

    assert(cognition_load(&restored, "missing-cognition.dat") == -1);
    remove("test-cognition.dat");
    remove("test-cognition.dat.tmp");
    return 0;
}
