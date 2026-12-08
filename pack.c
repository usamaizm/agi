#include "pack.h"
#include <stdio.h>

typedef struct {
    char a;
    int b;
    short c;
} NormalData;

void pack_init(void* state) {
    PackState* ps = (PackState*)state;
    ps->pack_count = 0;
    ps->bytes_saved = 0;
    ps->last_size = 0;
}

void pack_run(void* state) {
    PackState* ps = (PackState*)state;
    size_t normal_sz = sizeof(NormalData);
    size_t packed_sz = sizeof(PackedData);

    pack_sizeof(ps, "NormalData vs PackedData", normal_sz, packed_sz);

    printf("[pack] NormalData: %zu bytes, PackedData: %zu bytes (saved %zu)\n",
           normal_sz, packed_sz, normal_sz - packed_sz);
}

void pack_cleanup(void* state) {
    (void)state;
}

size_t pack_sizeof(PackState* ps, const char* label, size_t normal_size, size_t packed_size) {
    if (!ps) return 0;
    ps->pack_count++;
    size_t saved = normal_size > packed_size ? normal_size - packed_size : 0;
    ps->bytes_saved += saved;
    ps->last_size = packed_size;
    printf("[pack_sizeof] %s: normal=%zu, packed=%zu, saved=%zu\n", label, normal_size, packed_size, saved);
    return packed_size;
}

float pack_get_savings(PackState* ps) {
    if (!ps || ps->pack_count == 0) return 0.0f;
    return (float)ps->bytes_saved / (float)ps->pack_count;
}

static PackState pack_state = {0};

PackState* pack_module_state(void) {
    return &pack_state;
}

Module* pack_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pack", &pack_state, pack_init, pack_run, pack_cleanup);
    }
    return &m;
}
