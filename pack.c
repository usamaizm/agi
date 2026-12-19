#include "pack.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>

static PackState pack_state = {0};

static int pack_report_valid(const PackReportMsg* m) {
    if (m->pack_count < 0 ||
        m->bytes_saved > (uint64_t)SIZE_MAX ||
        m->last_size > (uint64_t)SIZE_MAX) {
        return 0;
    }
    if (m->pack_count == 0) {
        return m->bytes_saved == 0 && m->last_size == 0;
    }
    return m->last_size > 0;
}

void pack_init(void* state) {
    if (state) memset(state, 0, sizeof(PackState));
}

void pack_run(void* state) {
    /* Ticking packs nothing and counts no demo. */
    (void)state;
}

void pack_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(PackState));
}

size_t pack_sizeof(PackState* ps, const char* label,
                   size_t normal_size, size_t packed_size) {
    if (!ps || !label || label[0] == '\0' ||
        normal_size == 0 || packed_size == 0 ||
        packed_size > normal_size ||
        ps->pack_count < 0 || ps->pack_count >= INT_MAX) {
        return 0;
    }
    size_t saved = normal_size - packed_size;
    if (saved > SIZE_MAX - ps->bytes_saved) return 0;
    ps->pack_count++;
    ps->bytes_saved += saved;
    ps->last_size = packed_size;
    return packed_size;
}

float pack_get_savings(PackState* ps) {
    if (!ps || ps->pack_count <= 0) return -1.0f;
    return (float)((double)ps->bytes_saved /
                   (double)ps->pack_count);
}

int pack_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PackReportMsg)) {
        return -1;
    }
    PackReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!pack_report_valid(&payload)) return -1;
    memset(&pack_state, 0, sizeof(pack_state));
    pack_state.pack_count = payload.pack_count;
    pack_state.bytes_saved = (size_t)payload.bytes_saved;
    pack_state.last_size = (size_t)payload.last_size;
    return 0;
}

PackState* pack_module_state(void) {
    return &pack_state;
}

Module* pack_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pack", &pack_state,
                      pack_init, pack_run, pack_cleanup);
    }
    return &m;
}
