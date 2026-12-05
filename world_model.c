#include "world_model.h"
#include "context.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

static WorldModelState state = {0};

void world_model_init(void* state_ptr) {
    WorldModelState* wm = (WorldModelState*)state_ptr;
    if (!wm) return;
    memset(wm, 0, sizeof(WorldModelState));
}

void world_model_run(void* state_ptr) {
    WorldModelState* wm = (WorldModelState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!wm || !ctx) return;
    if (wm->entity_count > 0 && rand() % 100 < 15) {
        wm->entities[rand() % wm->entity_count].confidence *= 0.99f;
        emit_action(ctx, ACTION_REWARD, 0.02f, 0);
    }
}

void world_model_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int world_model_observe_entity(WorldModelState* wm, const char* name, const char* type, float confidence) {
    if (!wm || !name || !type) return -1;
    for (int i = 0; i < wm->entity_count; i++) {
        if (strcmp(wm->entities[i].name, name) == 0) {
            strncpy(wm->entities[i].type, type, sizeof(wm->entities[i].type) - 1);
            wm->entities[i].type[sizeof(wm->entities[i].type) - 1] = '\0';
            wm->entities[i].confidence = confidence;
            wm->entities[i].last_seen = time(NULL);
            return i;
        }
    }
    if (wm->entity_count >= WORLD_MODEL_MAX_ENTITIES) return -1;
    WorldEntity* e = &wm->entities[wm->entity_count++];
    strncpy(e->name, name, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';
    strncpy(e->type, type, sizeof(e->type) - 1);
    e->type[sizeof(e->type) - 1] = '\0';
    e->confidence = confidence;
    e->last_seen = time(NULL);
    return wm->entity_count - 1;
}

int world_model_add_relation(WorldModelState* wm, const char* from, const char* relation, const char* to, float confidence) {
    if (!wm || !from || !relation || !to || wm->relation_count >= WORLD_MODEL_MAX_RELATIONS) return -1;
    WorldRelation* r = &wm->relations[wm->relation_count++];
    strncpy(r->from, from, sizeof(r->from) - 1);
    r->from[sizeof(r->from) - 1] = '\0';
    strncpy(r->relation, relation, sizeof(r->relation) - 1);
    r->relation[sizeof(r->relation) - 1] = '\0';
    strncpy(r->to, to, sizeof(r->to) - 1);
    r->to[sizeof(r->to) - 1] = '\0';
    r->confidence = confidence;
    return wm->relation_count - 1;
}

const WorldEntity* world_model_find_entity(WorldModelState* wm, const char* name) {
    if (!wm || !name) return NULL;
    for (int i = 0; i < wm->entity_count; i++) {
        if (strcmp(wm->entities[i].name, name) == 0) return &wm->entities[i];
    }
    return NULL;
}

WorldModelState* world_model_module_state(void) {
    return &state;
}

Module* world_model_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "world_model", &state, world_model_init, world_model_run, world_model_cleanup);
    }
    return &m;
}
