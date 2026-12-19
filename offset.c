#include "offset.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>

static OffsetState offset_state = {0};

typedef struct {
    int x;
    double y;
    char z;
} DemoStruct;

static int offset_report_valid(const OffsetReportMsg* m) {
    if (m->offset_count < 0 ||
        m->last_offset > (uint64_t)SIZE_MAX ||
        m->last_struct_size > (uint64_t)SIZE_MAX) {
        return 0;
    }
    if (m->offset_count == 0) {
        return m->last_offset == 0 &&
               m->last_struct_size == 0;
    }
    return m->last_struct_size == 0 ||
           m->last_offset < m->last_struct_size;
}

void offset_init(void* state) {
    if (state) memset(state, 0, sizeof(OffsetState));
}

void offset_run(void* state) {
    /* Ticking computes and counts no demo layout. */
    (void)state;
}

void offset_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(OffsetState));
}

size_t offset_calc(OffsetState* os, size_t offset,
                   const char* member) {
    if (!os || !member || member[0] == '\0' ||
        os->offset_count < 0 ||
        os->offset_count >= INT_MAX ||
        (os->last_struct_size > 0 &&
         offset >= os->last_struct_size)) {
        return (size_t)-1;
    }
    os->offset_count++;
    os->last_offset = offset;
    return offset;
}

size_t offset_get(OffsetState* os) {
    return os ? os->last_offset : (size_t)-1;
}

int offset_container_of_demo(OffsetState* os) {
    if (!os) return -1;
    DemoStruct d = {42, 3.14, 'A'};
    char* member_ptr = &d.z;
    DemoStruct* recovered =
        CONTAINER_OF(member_ptr, DemoStruct, z);
    return (recovered == &d && recovered->x == 42 &&
            recovered->z == 'A') ? 0 : -1;
}

int offset_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(OffsetReportMsg)) {
        return -1;
    }
    OffsetReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!offset_report_valid(&payload)) return -1;
    memset(&offset_state, 0, sizeof(offset_state));
    offset_state.offset_count = payload.offset_count;
    offset_state.last_offset = (size_t)payload.last_offset;
    offset_state.last_struct_size =
        (size_t)payload.last_struct_size;
    return 0;
}

OffsetState* offset_module_state(void) {
    return &offset_state;
}

Module* offset_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "offset", &offset_state,
                      offset_init, offset_run, offset_cleanup);
    }
    return &m;
}
