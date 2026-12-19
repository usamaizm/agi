#include "value.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static ValueState value_state = {0};

static int value_report_valid(const ValueReportMsg* m) {
    if (m->conversions < 0 || m->last_field < -1 ||
        m->last_field > 1) {
        return 0;
    }
    if (m->last_field == -1) {
        return m->int_value == 0 && m->float_value == 0.0f &&
               m->conversions == 0;
    }
    if (m->conversions == 0) return 0;
    if (m->last_field == 0) return m->float_value == 0.0f;
    return m->int_value == 0 && isfinite(m->float_value);
}

void value_init(void* state) {
    if (!state) return;
    memset(state, 0, sizeof(ValueState));
    ((ValueState*)state)->last_field = -1;
}

void value_run(void* state) {
    /* Ticking sets and converts nothing. */
    (void)state;
}

void value_cleanup(void* state) {
    value_init(state);
}

void value_set_int(ValueState* ass, int i) {
    if (!ass || ass->conversions < 0 ||
        ass->conversions >= INT_MAX) {
        return;
    }
    ass->value.i = i;
    ass->last_field = 0;
    ass->conversions++;
}

void value_set_float(ValueState* ass, float f) {
    if (!ass || !isfinite(f) || ass->conversions < 0 ||
        ass->conversions >= INT_MAX) {
        return;
    }
    ass->value.f = f;
    ass->last_field = 1;
    ass->conversions++;
}

int value_get_int(ValueState* ass) {
    return ass ? ass->value.i : 0;
}

float value_get_float(ValueState* ass) {
    return ass ? ass->value.f : 0.0f;
}

int value_conversions(ValueState* ass) {
    if (!ass || ass->conversions < 0) return -1;
    return ass->conversions;
}

int value_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ValueReportMsg)) {
        return -1;
    }
    ValueReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!value_report_valid(&payload)) return -1;
    memset(&value_state, 0, sizeof(value_state));
    if (payload.last_field == 0) {
        value_state.value.i = payload.int_value;
    } else if (payload.last_field == 1) {
        value_state.value.f = payload.float_value;
    }
    value_state.last_field = payload.last_field;
    value_state.conversions = payload.conversions;
    return 0;
}

ValueState* value_module_state(void) {
    return &value_state;
}

Module* value_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "value", &value_state,
                      value_init, value_run, value_cleanup);
    }
    return &m;
}
