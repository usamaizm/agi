#include "construct.h"

#include <limits.h>
#include <string.h>

static ConstructState construct_state;

static int construct_padded(const char* field, size_t size,
                            int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void construct_init(void* state) {
    ConstructState* cs = (ConstructState*)state;
    if (!cs) return;
    memset(cs, 0, sizeof(ConstructState));
}

void construct_run(void* state) {
    /* Ticking constructs and destroys nothing. */
    (void)state;
}

void construct_cleanup(void* state) {
    construct_init(state);
}

int construct_create(ConstructState* cs, const char* type,
                     int initial_value) {
    (void)initial_value; /* no object exists to initialize */
    if (!cs || !type || !type[0] || strlen(type) >= 64 ||
        cs->construction_count < 0 ||
        cs->construction_count >= INT_MAX ||
        cs->active_objects < 0 || cs->active_objects >= INT_MAX) {
        return -1; /* never truncates into a collision */
    }
    cs->construction_count++;
    cs->active_objects++;
    cs->last_constructed_id = cs->construction_count;
    memset(cs->last_type, 0, sizeof(cs->last_type));
    memcpy(cs->last_type, type, strlen(type) + 1);
    return cs->last_constructed_id;
}

int construct_destroy(ConstructState* cs, int object_id) {
    if (!cs || object_id <= 0 ||
        object_id > cs->last_constructed_id ||
        cs->active_objects <= 0 ||
        cs->destruction_count < 0 ||
        cs->destruction_count >= INT_MAX) {
        return -1;
    }
    cs->destruction_count++;
    cs->active_objects--;
    return 0;
}

int construct_active_count(ConstructState* cs) {
    return cs ? cs->active_objects : -1;
}

const char* construct_last_type(ConstructState* cs) {
    return cs ? cs->last_type : NULL;
}

int construct_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ConstructReportMsg)) {
        return -1;
    }
    ConstructReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.construction_count < 0 ||
        payload.destruction_count < 0 ||
        payload.active_objects < 0 ||
        payload.destruction_count > payload.construction_count ||
        payload.active_objects !=
            payload.construction_count - payload.destruction_count ||
        payload.last_constructed_id != payload.construction_count ||
        !construct_padded(payload.last_type, sizeof(payload.last_type),
                          payload.construction_count == 0) ||
        (payload.construction_count == 0 && payload.last_type[0] != '\0')) {
        return -1;
    }
    construct_state.construction_count = payload.construction_count;
    construct_state.destruction_count = payload.destruction_count;
    construct_state.active_objects = payload.active_objects;
    construct_state.last_constructed_id = payload.last_constructed_id;
    memcpy(construct_state.last_type, payload.last_type,
           sizeof(construct_state.last_type));
    return 0;
}

ConstructState* construct_module_state(void) {
    return &construct_state;
}

Module* construct_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "construct", &construct_state,
                      construct_init, construct_run,
                      construct_cleanup);
    }
    return &m;
}
