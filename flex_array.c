#include "flex_array.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static FlexArrayState state = {0};

static int flex_report_valid(const FlexArrayReportMsg* m) {
    if (m->length < 0 || m->creation_count < 0 ||
        m->total_size < 0) {
        return 0;
    }
    if (m->length == 0) {
        return m->total_size == 0 && m->last_element == 0;
    }
    int64_t exact = (int64_t)sizeof(FlexArrayInt) +
                    (int64_t)m->length * (int64_t)sizeof(int);
    return m->total_size == exact && m->creation_count > 0;
}

void flex_array_init(void* state_arg) {
    if (!state_arg) return;
    memset(state_arg, 0, sizeof(FlexArrayState));
}

void flex_array_run(void* state_arg) {
    /* Ticking allocates and fills nothing. */
    (void)state_arg;
}

void flex_array_cleanup(void* state_arg) {
    flex_array_init(state_arg);
}

size_t flex_array_sizeof(int count) {
    if (count <= 0) return 0;
    if ((size_t)count >
        (SIZE_MAX - sizeof(FlexArrayInt)) / sizeof(int)) {
        return 0;
    }
    return sizeof(FlexArrayInt) + (size_t)count * sizeof(int);
}

FlexArrayInt* flex_array_create(int count) {
    size_t size = flex_array_sizeof(count);
    if (size == 0) return NULL;
    FlexArrayInt* fa = (FlexArrayInt*)malloc(size);
    if (!fa) return NULL;
    memset(fa, 0, size);
    fa->count = count;
    return fa;
}

int flex_array_get(FlexArrayInt* fa, int index) {
    if (!fa || index < 0 || index >= fa->count) return -1;
    return fa->data[index];
}

int flex_array_free(FlexArrayInt* fa) {
    if (!fa) return -1;
    free(fa);
    return 0;
}

int flex_array_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FlexArrayReportMsg)) {
        return -1;
    }
    FlexArrayReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!flex_report_valid(&payload)) return -1;
    memset(&state, 0, sizeof(state));
    state.length = payload.length;
    state.total_size = (size_t)payload.total_size;
    state.last_element = payload.last_element;
    state.creation_count = payload.creation_count;
    return 0;
}

FlexArrayState* flex_array_module_state(void) {
    return &state;
}

Module* flex_array_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "flex_array", &state,
                      flex_array_init, flex_array_run, flex_array_cleanup);
    }
    return &m;
}
