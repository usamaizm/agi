#include "compound.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static CompoundState state = {0};

static int compound_str_padded(const char* field, size_t size,
                               int nonempty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size) return 0;
    if (nonempty && i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void compound_init(void* state_) {
    CompoundState* cs = (CompoundState*)state_;
    if (!cs) return;
    memset(cs, 0, sizeof(CompoundState));
    cs->current.type = COMPOUND_NONE;
    cs->last_type = COMPOUND_NONE;
}

void compound_run(void* state_) {
    /* Ticking compounds nothing. */
    (void)state_;
}

void compound_cleanup(void* state_) {
    compound_init(state_);
}

static Compound compound_none(void) {
    Compound c;
    memset(&c, 0, sizeof(c));
    c.type = COMPOUND_NONE;
    return c;
}

static Compound compound_record(CompoundState* cs, Compound c) {
    if (cs) {
        if (cs->compound_count < 0 ||
            cs->compound_count >= INT_MAX) {
            return compound_none(); /* state untouched */
        }
        cs->current = c;
        cs->compound_count++;
        cs->last_type = c.type;
    }
    return c;
}

Compound compound_make_int(CompoundState* cs, int val) {
    Compound c;
    memset(&c, 0, sizeof(c));
    c.type = COMPOUND_INT;
    c.data.i = val;
    return compound_record(cs, c);
}

Compound compound_make_float(CompoundState* cs, float val) {
    if (!isfinite(val)) return compound_none();
    Compound c;
    memset(&c, 0, sizeof(c));
    c.type = COMPOUND_FLOAT;
    c.data.f = val;
    return compound_record(cs, c);
}

Compound compound_make_str(CompoundState* cs, const char* str) {
    if (!str || !str[0] || strlen(str) >= COMPOUND_STR_MAX) {
        return compound_none(); /* never truncates */
    }
    Compound c;
    memset(&c, 0, sizeof(c));
    c.type = COMPOUND_STR;
    memcpy(c.data.s, str, strlen(str) + 1);
    return compound_record(cs, c);
}

int compound_get_int(CompoundState* cs) {
    if (!cs || cs->current.type != COMPOUND_INT) return 0;
    return cs->current.data.i;
}

float compound_get_float(CompoundState* cs) {
    if (!cs || cs->current.type != COMPOUND_FLOAT) return 0.0f;
    return cs->current.data.f;
}

const char* compound_get_str(CompoundState* cs) {
    if (!cs || cs->current.type != COMPOUND_STR) return NULL;
    return cs->current.data.s;
}

CompoundType compound_get_type(CompoundState* cs) {
    if (!cs) return COMPOUND_NONE;
    if (cs->current.type < COMPOUND_NONE ||
        cs->current.type > COMPOUND_STR) {
        return COMPOUND_NONE;
    }
    return cs->current.type;
}

int compound_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CompoundReportMsg)) {
        return -1;
    }
    CompoundReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.compound_count < 1 ||
        (payload.type != COMPOUND_INT &&
         payload.type != COMPOUND_FLOAT &&
         payload.type != COMPOUND_STR) ||
        (payload.type == COMPOUND_INT &&
         (payload.value_float != 0.0f ||
          !compound_str_padded(payload.value_str,
                               sizeof(payload.value_str), 0) ||
          payload.value_str[0] != '\0')) ||
        (payload.type == COMPOUND_FLOAT &&
         (payload.value_int != 0 || !isfinite(payload.value_float) ||
          payload.value_str[0] != '\0' ||
          !compound_str_padded(payload.value_str,
                               sizeof(payload.value_str), 0))) ||
        (payload.type == COMPOUND_STR &&
         (payload.value_int != 0 || payload.value_float != 0.0f ||
          !compound_str_padded(payload.value_str,
                               sizeof(payload.value_str), 1)))) {
        return -1;
    }
    Compound c;
    memset(&c, 0, sizeof(c));
    c.type = (CompoundType)payload.type;
    if (payload.type == COMPOUND_INT) {
        c.data.i = payload.value_int;
    } else if (payload.type == COMPOUND_FLOAT) {
        c.data.f = payload.value_float;
    } else {
        memcpy(c.data.s, payload.value_str, sizeof(c.data.s));
    }
    state.current = c;
    state.compound_count = payload.compound_count;
    state.last_type = c.type;
    return 0;
}

CompoundState* compound_module_state(void) {
    return &state;
}

Module* compound_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compound", &state, compound_init,
                      compound_run, compound_cleanup);
    }
    return &m;
}
