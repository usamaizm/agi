#include "number.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static NumberState number_state = {0};

static int valid_label(const char* label, size_t size) {
    size_t i = 0;
    while (i < size && label[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (label[i] != '\0') return 0;
    }
    return 1;
}

void number_init(void* state) {
    NumberState* ns = (NumberState*)state;
    if (!ns) return;
    *ns = (NumberState){
        .type = 0,
        .value = { .i = 0 },
        .convert_count = 0
    };
    memcpy(ns->label, "number", sizeof("number"));
}

void number_run(void* state) {
    (void)state;
}

void number_cleanup(void* state) {
    NumberState* ns = (NumberState*)state;
    if (ns) memset(ns, 0, sizeof(*ns));
}

void number_set_int(NumberState* ns, int val) {
    if (!ns) return;
    ns->type = 0;
    ns->value.i = val;
}

void number_set_float(NumberState* ns, float val) {
    if (!ns || !isfinite(val)) return;
    ns->type = 1;
    ns->value.f = val;
}

static void count_convert(NumberState* ns) {
    if (ns->convert_count < INT_MAX) ns->convert_count++;
}

int number_get_int(NumberState* ns) {
    if (!ns) return 0;
    if (ns->type == 0) return ns->value.i;
    if (ns->type != 1 || !isfinite(ns->value.f)) return 0;
    count_convert(ns);
    if (ns->value.f >= (float)INT_MAX) return INT_MAX;
    if (ns->value.f <= (float)INT_MIN) return INT_MIN;
    return (int)ns->value.f;
}

float number_get_float(NumberState* ns) {
    if (!ns) return 0.0f;
    if (ns->type == 1) return ns->value.f;
    if (ns->type != 0) return 0.0f;
    count_convert(ns);
    return (float)ns->value.i;
}

int number_get_type(NumberState* ns) {
    return ns ? ns->type : 0;
}

int number_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NumberReportMsg)) {
        return -1;
    }
    NumberReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.convert_count < 0 ||
        !valid_label(payload.label, sizeof(payload.label))) {
        return -1;
    }
    if (payload.type == 0) {
        if (payload.f != 0.0f) return -1;
    } else if (payload.type == 1) {
        if (payload.i != 0 || !isfinite(payload.f)) return -1;
    } else {
        return -1;
    }
    number_state.type = (int)payload.type;
    if (payload.type == 0) {
        number_state.value.i = (int)payload.i;
    } else {
        number_state.value.f = payload.f;
    }
    memcpy(number_state.label, payload.label, sizeof(number_state.label));
    number_state.convert_count = (int)payload.convert_count;
    return 0;
}

NumberState* number_module_state(void) {
    return &number_state;
}

Module* number_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "number", &number_state, number_init, number_run, number_cleanup);
    }
    return &m;
}
