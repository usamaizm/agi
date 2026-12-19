#include "void_pointer.h"
#include <limits.h>
#include <string.h>

static VoidPointerState state = {0};

static int void_report_valid(const VoidPointerReportMsg* m) {
    if (m->writes < 0 || m->reads < 0) return 0;
    if (m->writes == 0 && m->reads == 0) {
        return m->last_offset == -1;
    }
    return m->last_offset >= 0 && m->last_offset <= 60;
}

void void_pointer_init(void* state_arg) {
    VoidPointerState* vps = (VoidPointerState*)state_arg;
    if (!vps) return;
    memset(vps, 0, sizeof(*vps));
    vps->last_offset = -1;
}

void void_pointer_run(void* state_arg) {
    /* Ticking writes and reads nothing. */
    (void)state_arg;
}

void void_pointer_cleanup(void* state_arg) {
    void_pointer_init(state_arg);
}

void* void_pointer_write(VoidPointerState* vps, int offset, int value) {
    if (!vps || offset < 0 ||
        offset > (int)sizeof(vps->buffer) - (int)sizeof(int) ||
        vps->writes < 0 || vps->writes >= INT_MAX) {
        return NULL;
    }
    void* ptr = VOID_PTR_ADD(vps->buffer, offset);
    memcpy(ptr, &value, sizeof(value));
    vps->writes++;
    vps->last_offset = offset;
    return ptr;
}

int void_pointer_read(VoidPointerState* vps, int offset) {
    if (!vps || offset < 0 ||
        offset > (int)sizeof(vps->buffer) - (int)sizeof(int) ||
        vps->reads < 0 || vps->reads >= INT_MAX) {
        return -1;
    }
    int value;
    memcpy(&value, VOID_PTR_ADD(vps->buffer, offset), sizeof(value));
    vps->reads++;
    vps->last_offset = offset;
    return value;
}

void* void_pointer_at(VoidPointerState* vps, int offset) {
    if (!vps || offset < 0 ||
        offset >= (int)sizeof(vps->buffer)) {
        return NULL;
    }
    return VOID_PTR_ADD(vps->buffer, offset);
}

int void_pointer_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(VoidPointerReportMsg)) {
        return -1;
    }
    VoidPointerReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!void_report_valid(&payload)) return -1;
    memset(&state, 0, sizeof(state));
    state.writes = payload.writes;
    state.reads = payload.reads;
    state.last_offset = payload.last_offset;
    return 0;
}

VoidPointerState* void_pointer_module_state(void) {
    return &state;
}

Module* void_pointer_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "void_pointer", &state,
                      void_pointer_init, void_pointer_run,
                      void_pointer_cleanup);
    }
    return &m;
}
