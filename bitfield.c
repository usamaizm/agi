#include "bitfield.h"
#include <limits.h>
#include <string.h>

static BitFieldState state = {0};

static void bitfield_derive(BitFieldState* bs) {
    bs->size_bytes = (int)sizeof(BitField);
    bs->bits_used = 1 + 1 + 1 + 5 + 8;
}

static int bitfield_report_valid(const BitfieldReportMsg* m) {
    return (m->flag_a == 0 || m->flag_a == 1) &&
           (m->flag_b == 0 || m->flag_b == 1) &&
           (m->flag_c == 0 || m->flag_c == 1) &&
           m->count <= 31 && m->id <= 255;
}

void bitfield_init(void* state_arg) {
    BitFieldState* bs = (BitFieldState*)state_arg;
    if (!bs) return;
    memset(bs, 0, sizeof(*bs));
    bitfield_derive(bs);
}

void bitfield_run(void* state_arg) {
    /* Ticking packs nothing. */
    (void)state_arg;
}

void bitfield_cleanup(void* state_arg) {
    bitfield_init(state_arg);
}

void bitfield_set_flags(BitFieldState* bs, int a, int b, int c) {
    if (!bs) return;
    if (!((a == 0 || a == 1) && (b == 0 || b == 1) &&
          (c == 0 || c == 1))) {
        return;
    }
    bs->bf.flag_a = (unsigned int)a & 1u;
    bs->bf.flag_b = (unsigned int)b & 1u;
    bs->bf.flag_c = (unsigned int)c & 1u;
}

int bitfield_get_flags(BitFieldState* bs) {
    if (!bs) return -1;
    return (int)((bs->bf.flag_a << 2) | (bs->bf.flag_b << 1) |
                 bs->bf.flag_c);
}

int bitfield_set_count(BitFieldState* bs, unsigned int count) {
    if (!bs || count > 31) return -1;
    bs->bf.count = count & 31u;
    return 0;
}

unsigned int bitfield_get_count(BitFieldState* bs) {
    return bs ? bs->bf.count : UINT_MAX;
}

int bitfield_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(BitfieldReportMsg)) {
        return -1;
    }
    BitfieldReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!bitfield_report_valid(&payload)) return -1;
    memset(&state, 0, sizeof(state));
    state.bf.flag_a = (unsigned int)payload.flag_a & 1u;
    state.bf.flag_b = (unsigned int)payload.flag_b & 1u;
    state.bf.flag_c = (unsigned int)payload.flag_c & 1u;
    state.bf.count = payload.count & 31u;
    state.bf.id = payload.id & 255u;
    bitfield_derive(&state);
    return 0;
}

BitFieldState* bitfield_module_state(void) {
    return &state;
}

Module* bitfield_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "bitfield", &state,
                      bitfield_init, bitfield_run, bitfield_cleanup);
    }
    return &m;
}
