#include "void_pointer.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

void void_pointer_init(void* state) {
    VoidPointerState* vps = (VoidPointerState*)state;
    memset(vps->buffer, 0, sizeof(vps->buffer));
    vps->writes = 0;
    vps->reads = 0;
    vps->last_offset = 0;
}

void void_pointer_run(void* state) {
    VoidPointerState* vps = (VoidPointerState*)state;

    int* p = (int*)VOID_PTR_ADD(vps->buffer, 0);
    *p = 0xDEAD;
    vps->writes++;

    uint16_t* q = (uint16_t*)VOID_PTR_ADD(vps->buffer, 4);
    *q = UINT16_C(0xBEEF);
    vps->writes++;

    char* r = (char*)VOID_PTR_ADD(vps->buffer, 6);
    *r = 'A';
    vps->writes++;

    int v1 = void_pointer_read(vps, 0);
    int v2 = void_pointer_read(vps, 4);
    int v3 = void_pointer_read(vps, 6);
    (void)v1; (void)v2; (void)v3;
    void* ptr8 = void_pointer_at(vps, 8);
    int diff = VOID_PTR_DIFF(ptr8, vps->buffer);
    (void)diff;
}

void void_pointer_cleanup(void* state) {
    (void)state;
}

void* void_pointer_write(VoidPointerState* vps, int offset, int value) {
    if (!vps || offset < 0 || offset >= (int)sizeof(vps->buffer)) return NULL;
    void* ptr = VOID_PTR_ADD(vps->buffer, offset);
    *(int*)ptr = value;
    vps->writes++;
    vps->last_offset = offset;
    return ptr;
}

int void_pointer_read(VoidPointerState* vps, int offset) {
    if (!vps || offset < 0 || offset >= (int)sizeof(vps->buffer)) return -1;
    vps->reads++;
    vps->last_offset = offset;
    return *(int*)VOID_PTR_ADD(vps->buffer, offset);
}

void* void_pointer_at(VoidPointerState* vps, int offset) {
    if (!vps || offset < 0 || offset >= (int)sizeof(vps->buffer)) return NULL;
    return VOID_PTR_ADD(vps->buffer, offset);
}

static VoidPointerState state = {0};

VoidPointerState* void_pointer_module_state(void) {
    return &state;
}

Module* void_pointer_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "void_pointer", &state,
                      void_pointer_init, void_pointer_run, void_pointer_cleanup);
    }
    return &m;
}
