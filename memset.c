#include "memset.h"
#include "context.h"

void memset_init(void* state) {
    MemsetState* m = (MemsetState*)state;
    m->zero_count = 0;
    m->last_size = 0;
    m->bytes_zeroed = 0;
}

void memset_run(void* state) {
    MemsetState* m = (MemsetState*)state;
    SystemContext* ctx = agi_context();
    if (!m || !ctx) return;
    if (m->zero_count > 0) {
        context_add_reward(0.04f, 0);
    }
}

void memset_cleanup(void* state) {
    (void)state;
}

void* memset_zero(void* ptr, size_t size) {
    if (!ptr || size == 0) return ptr;
    memset(ptr, 0, size);
    MemsetState* m = memset_module_state();
    m->zero_count++;
    m->last_size = size;
    m->bytes_zeroed += size;
    return ptr;
}

static MemsetState state = {0};

MemsetState* memset_module_state(void) {
    return &state;
}

Module* memset_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "memset", &state, memset_init, memset_run, memset_cleanup);
    }
    return &m;
}
