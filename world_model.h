#ifndef WORLD_MODEL_H
#define WORLD_MODEL_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define WORLD_MODEL_MAX_ENTITIES 128
#define WORLD_MODEL_MAX_RELATIONS 128
#define WORLD_MODEL_MAX_PREDICTIONS 128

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
    char focus[48];
    char predicted[48];
    float confidence;
    int scored;
    int occurred; /* -1 until scored, otherwise 0 or 1 */
} WorldPrediction;

typedef struct {
    WorldEntity entities[WORLD_MODEL_MAX_ENTITIES];
    WorldRelation relations[WORLD_MODEL_MAX_RELATIONS];
    WorldPrediction predictions[WORLD_MODEL_MAX_PREDICTIONS];
    int entity_count;
    int relation_count;
    int prediction_count;
    int scored_prediction_count;
    double prediction_brier_sum;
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

/* Register one prediction for each direct relation whose predicate is
 * exactly "causes" and whose source is focus. The source must already
 * be observed. Relation confidence is treated as the predicted event
 * probability for v1; predictions are records, never observed facts.
 * Returns the number registered (0 if no causal effects), or -1 on
 * invalid input / insufficient capacity without partial registration. */
int world_model_predict(WorldModelState* wm, const char* focus);
/* Score a registered prediction exactly once against an explicit binary
 * outcome. Returns 0 on success, -1 for invalid index/outcome or a
 * repeated score. */
int world_model_score_prediction(WorldModelState* wm, int prediction_index,
                                  int occurred);
/* Mean Brier score over scored predictions; -1.0 when none are scored. */
float world_model_brier_score(const WorldModelState* wm);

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
#define WORLD_MODEL_CMD_MAGIC 0x574f4c31u
typedef enum { WORLD_MODEL_CMD_OBSERVE=1, WORLD_MODEL_CMD_ADD_RELATION=2, WORLD_MODEL_CMD_QUERY_ENTITY=3 } WorldModelCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[48]; char type_or_relation[32]; char to[48]; float confidence; } WorldModelCmdMsg;
/* Tranche 6: MSG_REQUEST observe/relation/query invoking real APIs. */
int world_model_handle_message(const Message* msg);

WorldModelState* world_model_module_state(void);
Module* world_model_module(void);

#endif
