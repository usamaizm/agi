#include "bitfield.h"
#include <stdio.h>

void bitfield_init(void* state) {
    BitFieldState* bs = (BitFieldState*)state;
    bs->bf.flag_a = 0;
    bs->bf.flag_b = 0;
    bs->bf.flag_c = 0;
    bs->bf.count = 0;
    bs->bf.id = 0;
    bs->bf.pad = 0;
    bs->size_bytes = sizeof(BitField);
    bs->bits_used = 1 + 1 + 1 + 5 + 8;
}

void bitfield_run(void* state) {
    BitFieldState* bs = (BitFieldState*)state;

    bitfield_set_flags(bs, 1, 0, 1);
    bitfield_set_count(bs, 15);
    bs->bf.id = 42;

    printf("[bitfield] size=%d bytes (%d bits used, %zu bits total)\n",
           bs->size_bytes, bs->bits_used, sizeof(BitField) * 8);
    printf("[bitfield] flags=(%d,%d,%d) count=%u id=%u pad=%d\n",
           bs->bf.flag_a, bs->bf.flag_b, bs->bf.flag_c,
           bs->bf.count, bs->bf.id, bs->bf.pad);
}

void bitfield_cleanup(void* state) {
    (void)state;
}

void bitfield_set_flags(BitFieldState* bs, int a, int b, int c) {
    if (!bs) return;
    bs->bf.flag_a = a ? 1 : 0;
    bs->bf.flag_b = b ? 1 : 0;
    bs->bf.flag_c = c ? 1 : 0;
}

int bitfield_get_flags(BitFieldState* bs) {
    if (!bs) return 0;
    return (bs->bf.flag_a << 2) | (bs->bf.flag_b << 1) | bs->bf.flag_c;
}

int bitfield_set_count(BitFieldState* bs, unsigned int count) {
    if (!bs || count > 31) return -1;
    bs->bf.count = count;
    return 0;
}

unsigned int bitfield_get_count(BitFieldState* bs) {
    return bs ? bs->bf.count : 0;
}

static BitFieldState state = {0};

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
