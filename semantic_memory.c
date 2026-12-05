#include "semantic_memory.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static SemanticMemoryState state = {0};

void semantic_memory_init(void* state_ptr) {
    SemanticMemoryState* sm = (SemanticMemoryState*)state_ptr;
    if (!sm) return;
    memset(sm, 0, sizeof(SemanticMemoryState));
}

void semantic_memory_run(void* state_ptr) {
    SemanticMemoryState* sm = (SemanticMemoryState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!sm || !ctx) return;
    if (sm->concept_count > 0 && rand() % 100 < 15) {
        sm->concepts[rand() % sm->concept_count].confidence += 0.001f;
        emit_action(ctx, ACTION_REWARD, 0.02f, 0);
    }
}

void semantic_memory_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int semantic_memory_add_concept(SemanticMemoryState* sm, const char* concept, const char* category, float confidence) {
    if (!sm || !concept || !category) return -1;
    for (int i = 0; i < sm->concept_count; i++) {
        if (strcmp(sm->concepts[i].concept, concept) == 0) {
            strncpy(sm->concepts[i].category, category, sizeof(sm->concepts[i].category) - 1);
            sm->concepts[i].category[sizeof(sm->concepts[i].category) - 1] = '\0';
            sm->concepts[i].confidence = confidence;
            return i;
        }
    }
    if (sm->concept_count >= SEMANTIC_MEMORY_MAX_CONCEPTS) return -1;
    SemanticConcept* c = &sm->concepts[sm->concept_count++];
    strncpy(c->concept, concept, sizeof(c->concept) - 1);
    c->concept[sizeof(c->concept) - 1] = '\0';
    strncpy(c->category, category, sizeof(c->category) - 1);
    c->category[sizeof(c->category) - 1] = '\0';
    c->confidence = confidence;
    return sm->concept_count - 1;
}

int semantic_memory_add_relation(SemanticMemoryState* sm, const char* from, const char* relation, const char* to, float strength) {
    if (!sm || !from || !relation || !to || sm->relation_count >= SEMANTIC_MEMORY_MAX_RELATIONS) return -1;
    SemanticRelation* r = &sm->relations[sm->relation_count++];
    strncpy(r->from, from, sizeof(r->from) - 1);
    r->from[sizeof(r->from) - 1] = '\0';
    strncpy(r->relation, relation, sizeof(r->relation) - 1);
    r->relation[sizeof(r->relation) - 1] = '\0';
    strncpy(r->to, to, sizeof(r->to) - 1);
    r->to[sizeof(r->to) - 1] = '\0';
    r->strength = strength;
    return sm->relation_count - 1;
}

const SemanticConcept* semantic_memory_find_concept(SemanticMemoryState* sm, const char* concept) {
    if (!sm || !concept) return NULL;
    for (int i = 0; i < sm->concept_count; i++) {
        if (strcmp(sm->concepts[i].concept, concept) == 0) return &sm->concepts[i];
    }
    return NULL;
}

SemanticMemoryState* semantic_memory_module_state(void) {
    return &state;
}

Module* semantic_memory_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "semantic_memory", &state, semantic_memory_init, semantic_memory_run, semantic_memory_cleanup);
    }
    return &m;
}
