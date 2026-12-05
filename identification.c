#include "identification.h"
#include <string.h>
#include <time.h>
#include "context.h"

void identification_init(void* state) {
    IdentificationState* ids = (IdentificationState*)state;
    ids->id = 0;
    ids->name[0] = '\0';
    ids->type = 0;
    ids->created_at = 0;
    ids->verified_flag = 0;
    ids->metadata[0] = '\0';
}

void identification_run(void* state) {
    IdentificationState* ids = (IdentificationState*)state;
    if (!ids) return;
    if (ids->verified_flag) {
        context_add_reward(0.2f, 0);
    }
}

void identification_cleanup(void* state) {
    (void)state;
}

void identification_create(IdentificationState* ids, int id, const char* name, int type) {
    if (!ids || !name) return;
    ids->id = id;
    strncpy(ids->name, name, sizeof(ids->name) - 1);
    ids->name[sizeof(ids->name) - 1] = '\0';
    ids->type = type;
    ids->created_at = time(NULL);
    ids->verified_flag = 0;
}

void identification_verify(IdentificationState* ids) {
    if (!ids) return;
    ids->verified_flag = 1;
}

int identification_is_verified(IdentificationState* ids) {
    return ids ? ids->verified_flag : 0;
}

void identification_get_name(IdentificationState* ids, char* out, int max) {
    if (!ids || !out || max <= 0) return;
    strncpy(out, ids->name, (size_t)max - 1);
    out[max - 1] = '\0';
}

static IdentificationState state = {0};

IdentificationState* identification_module_state(void) {
    return &state;
}

Module* identification_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "identification", &state, identification_init, identification_run, identification_cleanup);
    }
    return &m;
}
