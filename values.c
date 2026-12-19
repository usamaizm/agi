#include "values.h"
#include <string.h>

static ValuesState state = {0};

static int values_report_valid(const ValuesReportMsg* m) {
    if (m->last_access < -1 || m->last_access > 1) return 0;
    if (m->last_access == -1) return m->a == 0 && m->b == 0;
    return 1;
}

void values_init(void* state_arg) {
    ValuesState* as = (ValuesState*)state_arg;
    if (!as) return;
    memset(as, 0, sizeof(*as));
    as->last_access = -1;
}

void values_run(void* state_arg) {
    /* Ticking sets nothing. */
    (void)state_arg;
}

void values_cleanup(void* state_arg) {
    values_init(state_arg);
}

int values_set_ab(ValuesState* as, int a, int b) {
    if (!as) return -1;
    as->value.ab.a = a;
    as->value.ab.b = b;
    as->last_access = 0;
    return 0;
}

int values_set_xy(ValuesState* as, int x, int y) {
    if (!as) return -1;
    as->value.xy.x = x;
    as->value.xy.y = y;
    as->last_access = 1;
    return 0;
}

int values_get_raw(ValuesState* as, int index) {
    if (!as || index < 0 || index > 1) return -1;
    return as->value.raw[index];
}

int values_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ValuesReportMsg)) {
        return -1;
    }
    ValuesReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!values_report_valid(&payload)) return -1;
    memset(&state, 0, sizeof(state));
    state.value.raw[0] = payload.a;
    state.value.raw[1] = payload.b;
    state.last_access = payload.last_access;
    return 0;
}

ValuesState* values_module_state(void) { return &state; }

Module* values_module(void) {
    static Module m = {0};
    if (!m.name[0])
        module_create(&m, "values", &state, values_init, values_run, values_cleanup);
    return &m;
}
