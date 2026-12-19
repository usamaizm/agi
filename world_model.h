#ifndef WORLD_MODEL_H
#define WORLD_MODEL_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Appends exactly; a name or type that does not fit whole,
 * a duplicate entity, or a confidence outside finite 0..1
 * rejects instead of truncating or silently replacing the
 * recorded entity. */
int world_model_observe_entity(WorldModelState* wm, const char* name, const char* type, float confidence);
/* Appends exactly; a field that does not fit whole, a
 * duplicate relation, or a confidence outside finite 0..1
 * rejects. */
int world_model_add_relation(WorldModelState* wm, const char* from, const char* relation, const char* to, float confidence);
const WorldEntity* world_model_find_entity(WorldModelState* wm, const char* name);

/* Binary MSG_NOTIFY payload: one producer-reported entity
 * appended exactly; nothing is observed or related by
 * message and relations are untouched. confidence is
 * finite 0..1, last_seen >= 0 (0 = unreported). */
typedef struct {
    char name[48];     /* zero-padded */
    char type[32];     /* zero-padded */
    float confidence;  /* finite 0..1 */
    int64_t last_seen; /* >= 0 */
} WorldModelReportMsg;

/* Real handler (dummy-handler tranche 37): MSG_NOTIFY
 * WorldModelReportMsg appends the producer-reported
 * entity exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int world_model_handle_message(const Message* msg);

WorldModelState* world_model_module_state(void);
Module* world_model_module(void);

#endif
