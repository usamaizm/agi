#ifndef WORLD_MODEL_H
#define WORLD_MODEL_H

#include "module.h"
#include <time.h>

#define WORLD_MODEL_MAX_ENTITIES 128
#define WORLD_MODEL_MAX_RELATIONS 128

typedef struct {
    char name[48];
    char type[32];
    float confidence;
    time_t last_seen;
} WorldEntity;

typedef struct {
    char from[48];
    char relation[32];
    char to[48];
    float confidence;
} WorldRelation;

typedef struct {
    WorldEntity entities[WORLD_MODEL_MAX_ENTITIES];
    WorldRelation relations[WORLD_MODEL_MAX_RELATIONS];
    int entity_count;
    int relation_count;
} WorldModelState;

void world_model_init(void* state);
void world_model_run(void* state);
void world_model_cleanup(void* state);

int world_model_observe_entity(WorldModelState* wm, const char* name, const char* type, float confidence);
int world_model_add_relation(WorldModelState* wm, const char* from, const char* relation, const char* to, float confidence);
const WorldEntity* world_model_find_entity(WorldModelState* wm, const char* name);

WorldModelState* world_model_module_state(void);
Module* world_model_module(void);

#endif
