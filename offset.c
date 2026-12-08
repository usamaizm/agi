#include "offset.h"
#include <stdio.h>

typedef struct {
    int x;
    double y;
    char z;
} DemoStruct;

void offset_init(void* state) {
    OffsetState* os = (OffsetState*)state;
    os->offset_count = 0;
    os->last_offset = 0;
    os->last_struct_size = 0;
}

void offset_run(void* state) {
    OffsetState* os = (OffsetState*)state;

    offset_calc(os, OFFSETOF(DemoStruct, x), "x");
    offset_calc(os, OFFSETOF(DemoStruct, y), "y");
    offset_calc(os, OFFSETOF(DemoStruct, z), "z");
    os->last_struct_size = sizeof(DemoStruct);

    offset_container_of_demo(os);

    printf("[offset] DemoStruct size: %zu bytes\n", os->last_struct_size);
}

void offset_cleanup(void* state) {
    (void)state;
}

size_t offset_calc(OffsetState* os, size_t offset, const char* member) {
    if (!os) return 0;
    os->offset_count++;
    os->last_offset = offset;
    printf("[offset_calc] member=%s, offset=%zu\n", member, offset);
    return offset;
}

size_t offset_get(OffsetState* os) {
    return os ? os->last_offset : 0;
}

int offset_container_of_demo(OffsetState* os) {
    if (!os) return -1;
    DemoStruct d = {42, 3.14, 'A'};
    char* member_ptr = &d.z;
    DemoStruct* recovered = CONTAINER_OF(member_ptr, DemoStruct, z);
    printf("[container_of] recovered.x=%d, recovered.y=%.2f, recovered.z=%c\n",
           recovered->x, recovered->y, recovered->z);
    return (recovered == &d) ? 0 : -1;
}

static OffsetState offset_state = {0};

OffsetState* offset_module_state(void) {
    return &offset_state;
}

Module* offset_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "offset", &offset_state, offset_init, offset_run, offset_cleanup);
    }
    return &m;
}
