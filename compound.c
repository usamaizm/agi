#include "compound.h"
#include <string.h>
#include "context.h"

void compound_init(void* state) {
    CompoundState* cs = (CompoundState*)state;
    memset(cs, 0, sizeof(CompoundState));
    cs->current.type = COMPOUND_NONE;
}

void compound_run(void* state) {
    CompoundState* cs = (CompoundState*)state;
    if (!cs) return;
    if (cs->compound_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void compound_cleanup(void* state) {
    (void)state;
}

Compound compound_make_int(CompoundState* cs, int val) {
    Compound c;
    c.type = COMPOUND_INT;
    c.data.i = val;
    if (cs) {
        cs->current = c;
        cs->compound_count++;
        cs->last_type = COMPOUND_INT;
    }
    return c;
}

Compound compound_make_float(CompoundState* cs, float val) {
    Compound c;
    c.type = COMPOUND_FLOAT;
    c.data.f = val;
    if (cs) {
        cs->current = c;
        cs->compound_count++;
        cs->last_type = COMPOUND_FLOAT;
    }
    return c;
}

Compound compound_make_str(CompoundState* cs, const char* str) {
    Compound c;
    c.type = COMPOUND_STR;
    if (str) {
        strncpy(c.data.s, str, COMPOUND_STR_MAX - 1);
        c.data.s[COMPOUND_STR_MAX - 1] = '\0';
    } else {
        c.data.s[0] = '\0';
    }
    if (cs) {
        cs->current = c;
        cs->compound_count++;
        cs->last_type = COMPOUND_STR;
    }
    return c;
}

int compound_get_int(CompoundState* cs) {
    if (!cs) return 0;
    return cs->current.data.i;
}

float compound_get_float(CompoundState* cs) {
    if (!cs) return 0.0f;
    return cs->current.data.f;
}

const char* compound_get_str(CompoundState* cs) {
    if (!cs) return NULL;
    return cs->current.data.s;
}

CompoundType compound_get_type(CompoundState* cs) {
    if (!cs) return COMPOUND_NONE;
    return cs->current.type;
}

static CompoundState state = {0};

CompoundState* compound_module_state(void) {
    return &state;
}

Module* compound_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compound", &state, compound_init, compound_run, compound_cleanup);
    }
    return &m;
}
