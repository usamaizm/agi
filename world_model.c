#include "world_model.h"
#include "memory_safety.h"
#include "semantic_tx_observation.h"

#include <math.h>
#include <string.h>
#include <time.h>

static WorldModelState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL, and nonempty. */
static int world_model_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int world_model_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

static int world_model_counts_valid(const WorldModelState* wm) {
    return wm->entity_count >= 0 &&
           wm->entity_count <= WORLD_MODEL_MAX_ENTITIES &&
           wm->relation_count >= 0 &&
           wm->relation_count <= WORLD_MODEL_MAX_RELATIONS;
}

void world_model_init(void* state_) {
    WorldModelState* wm = (WorldModelState*)state_;
    if (!wm) return;
    memset(wm, 0, sizeof(*wm));
}

void world_model_run(void* state_) {
    (void)state_;
}

void world_model_cleanup(void* state_) {
    world_model_init(state_);
}

int world_model_observe_entity(WorldModelState* wm, const char* name,
                               const char* type, float confidence) {
    if (!wm || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(wm->entities[0].name) || !type ||
        type[0] == '\0' ||
        strlen(type) >= sizeof(wm->entities[0].type) ||
        !world_model_unit(confidence) ||
        !world_model_counts_valid(wm) ||
        wm->entity_count >= WORLD_MODEL_MAX_ENTITIES) {
        return -1;
    }
    for (int i = 0; i < wm->entity_count; i++) {
        if (strcmp(wm->entities[i].name, name) == 0) return -1;
    }
    WorldEntity* e = &wm->entities[wm->entity_count];
    memset(e, 0, sizeof(*e));
    safe_strcpy(e->name, name, sizeof(e->name));
    safe_strcpy(e->type, type, sizeof(e->type));
    e->confidence = confidence;
    e->last_seen = time(NULL);
    wm->entity_count++;
    return wm->entity_count - 1;
}

int world_model_add_relation(WorldModelState* wm, const char* from,
                             const char* relation, const char* to,
                             float confidence) {
    if (!wm || !from || from[0] == '\0' ||
        strlen(from) >= sizeof(wm->relations[0].from) || !relation ||
        relation[0] == '\0' ||
        strlen(relation) >= sizeof(wm->relations[0].relation) || !to ||
        to[0] == '\0' || strlen(to) >= sizeof(wm->relations[0].to) ||
        !world_model_unit(confidence) ||
        !world_model_counts_valid(wm) ||
        wm->relation_count >= WORLD_MODEL_MAX_RELATIONS) {
        return -1;
    }
    for (int i = 0; i < wm->relation_count; i++) {
        if (strcmp(wm->relations[i].from, from) == 0 &&
            strcmp(wm->relations[i].relation, relation) == 0 &&
            strcmp(wm->relations[i].to, to) == 0) {
            return -1;
        }
    }
    WorldRelation* r = &wm->relations[wm->relation_count];
    memset(r, 0, sizeof(*r));
    safe_strcpy(r->from, from, sizeof(r->from));
    safe_strcpy(r->relation, relation, sizeof(r->relation));
    safe_strcpy(r->to, to, sizeof(r->to));
    r->confidence = confidence;
    wm->relation_count++;
    return wm->relation_count - 1;
}

int world_model_predict(WorldModelState* wm, const char* focus) {
    int matches = 0;
    int start;
    if (!wm || !focus || focus[0] == '\0' ||
        strlen(focus) >= sizeof(wm->predictions[0].focus) ||
        !world_model_counts_valid(wm) ||
        wm->prediction_count < 0 ||
        wm->prediction_count > WORLD_MODEL_MAX_PREDICTIONS ||
        wm->scored_prediction_count < 0 ||
        wm->scored_prediction_count > wm->prediction_count ||
        !isfinite(wm->prediction_brier_sum) ||
        wm->prediction_brier_sum < 0.0) {
        return -1;
    }
    if (!world_model_find_entity(wm, focus)) return -1;
    for (int i = 0; i < wm->relation_count; i++) {
        const WorldRelation* relation = &wm->relations[i];
        if (strcmp(relation->from, focus) == 0 &&
            strcmp(relation->relation, "causes") == 0) {
            matches++;
        }
    }
    if (matches == 0) return 0;
    if (matches > WORLD_MODEL_MAX_PREDICTIONS - wm->prediction_count) {
        return -1;
    }
    start = wm->prediction_count;
    for (int i = 0; i < wm->relation_count; i++) {
        const WorldRelation* relation = &wm->relations[i];
        if (strcmp(relation->from, focus) == 0 &&
            strcmp(relation->relation, "causes") == 0) {
            WorldPrediction* prediction = &wm->predictions[wm->prediction_count++];
            memset(prediction, 0, sizeof(*prediction));
            safe_strcpy(prediction->focus, focus, sizeof(prediction->focus));
            safe_strcpy(prediction->predicted, relation->to, sizeof(prediction->predicted));
            prediction->confidence = relation->confidence;
            prediction->occurred = -1;
        }
    }
    return wm->prediction_count - start;
}

int world_model_score_prediction(WorldModelState* wm, int prediction_index,
                                 int occurred) {
    WorldPrediction* prediction;
    double error;
    if (!wm || !world_model_counts_valid(wm) ||
        wm->prediction_count < 0 ||
        wm->prediction_count > WORLD_MODEL_MAX_PREDICTIONS ||
        wm->scored_prediction_count < 0 ||
        wm->scored_prediction_count > wm->prediction_count ||
        !isfinite(wm->prediction_brier_sum) ||
        wm->prediction_brier_sum < 0.0 ||
        prediction_index < 0 || prediction_index >= wm->prediction_count ||
        (occurred != 0 && occurred != 1)) {
        return -1;
    }
    prediction = &wm->predictions[prediction_index];
    if (prediction->scored || !world_model_unit(prediction->confidence)) {
        return -1;
    }
    error = (double)prediction->confidence - (double)occurred;
    wm->prediction_brier_sum += error * error;
    prediction->scored = 1;
    prediction->occurred = occurred;
    wm->scored_prediction_count++;
    return 0;
}

float world_model_brier_score(const WorldModelState* wm) {
    if (!wm || !world_model_counts_valid(wm) ||
        wm->prediction_count < 0 ||
        wm->prediction_count > WORLD_MODEL_MAX_PREDICTIONS ||
        wm->scored_prediction_count <= 0 ||
        wm->scored_prediction_count > wm->prediction_count ||
        !isfinite(wm->prediction_brier_sum) ||
        wm->prediction_brier_sum < 0.0) {
        return -1.0f;
    }
    return (float)(wm->prediction_brier_sum /
                   (double)wm->scored_prediction_count);
}

const WorldEntity* world_model_find_entity(WorldModelState* wm,
                                           const char* name) {
    if (!wm || !name || !world_model_counts_valid(wm)) return NULL;
    for (int i = 0; i < wm->entity_count; i++) {
        if (strcmp(wm->entities[i].name, name) == 0) {
            return &wm->entities[i];
        }
    }
    return NULL;
}


static int world_model_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(WorldModelCmdMsg)) return -1;
    WorldModelCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != WORLD_MODEL_CMD_MAGIC || !world_model_field(p.name, sizeof(p.name)) ||
        !world_model_counts_valid(&state)) return -1;
    if (p.op == WORLD_MODEL_CMD_OBSERVE) {
        if (!world_model_field(p.type_or_relation, sizeof(p.type_or_relation))) return -1;
        return world_model_observe_entity(&state, p.name, p.type_or_relation, p.confidence);
    }
    if (p.op == WORLD_MODEL_CMD_ADD_RELATION) {
        if (!world_model_field(p.type_or_relation, sizeof(p.type_or_relation)) ||
            !world_model_field(p.to, sizeof(p.to))) return -1;
        return world_model_add_relation(&state, p.name, p.type_or_relation, p.to, p.confidence);
    }
    if (p.op == WORLD_MODEL_CMD_QUERY_ENTITY) return world_model_find_entity(&state, p.name) ? 0 : -1;
    return -1;
}

int world_model_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return world_model_handle_command(msg);
    /* Semantic typed-TX pair (sensors -> world_model): a frame
     * claiming the contract is validated and grounded PROPOSED
     * by the consumer; rejections are counted there and fail
     * closed here. Other payloads keep their existing contract. */
    if (msg && msg->type == MSG_NOTIFY &&
        semantic_tx_observation_is_frame(msg->data, msg->size)) {
        return semantic_tx_observation_consume(msg->data, msg->size);
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WorldModelReportMsg)) {
        return -1;
    }
    WorldModelReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!world_model_field(payload.name, sizeof(payload.name)) ||
        !world_model_field(payload.type, sizeof(payload.type)) ||
        !world_model_unit(payload.confidence) ||
        payload.last_seen < 0 || !world_model_counts_valid(&state) ||
        state.entity_count >= WORLD_MODEL_MAX_ENTITIES) {
        return -1;
    }
    for (int i = 0; i < state.entity_count; i++) {
        if (strcmp(state.entities[i].name, payload.name) == 0) {
            return -1;
        }
    }
    WorldEntity* e = &state.entities[state.entity_count];
    memset(e, 0, sizeof(*e));
    memcpy(e->name, payload.name, sizeof(e->name));
    memcpy(e->type, payload.type, sizeof(e->type));
    e->confidence = payload.confidence;
    e->last_seen = (time_t)payload.last_seen;
    state.entity_count++;
    return 0;
}

WorldModelState* world_model_module_state(void) {
    return &state;
}

Module* world_model_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "world_model", &state, world_model_init,
                      world_model_run, world_model_cleanup);
    }
    return &m;
}
