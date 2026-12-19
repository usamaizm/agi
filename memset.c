#include "memset.h"

#include <limits.h>
#include <string.h>

static MemsetState state = {0};

void memset_init(void* state_) {
    MemsetState* m = (MemsetState*)state_;
    if (!m) return;
    memset(m, 0, sizeof(MemsetState));
}

void memset_run(void* state_) {
    /* Ticking zeroes nothing. */
    (void)state_;
}

void memset_cleanup(void* state_) {
    memset_init(state_);
}

void* memset_zero(void* ptr, size_t size) {
    if (!ptr) return NULL;
    if (size == 0) return ptr;
    if (state.zero_count < 0 || state.zero_count >= INT_MAX ||
        state.bytes_zeroed > (size_t)-1 - size) {
        return NULL; /* refuse rather than wrap the totals */
    }
    memset(ptr, 0, size);
    state.zero_count++;
    state.last_size = size;
    state.bytes_zeroed += size;
    return ptr;
}

int memset_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MemsetReportMsg)) {
        return -1;
    }
    MemsetReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.zero_count < 0 || payload.last_size < 0 ||
        payload.bytes_zeroed < 0 ||
        (payload.zero_count == 0 &&
         (payload.last_size != 0 || payload.bytes_zeroed != 0)) ||
        (payload.zero_count > 0 &&
         (payload.last_size == 0 ||
          payload.bytes_zeroed < payload.last_size ||
          payload.bytes_zeroed < payload.zero_count)) ||
        (payload.zero_count == 1 &&
         payload.bytes_zeroed != payload.last_size)) {
        return -1;
    }
    state.zero_count = payload.zero_count;
    state.last_size = (size_t)payload.last_size;
    state.bytes_zeroed = (size_t)payload.bytes_zeroed;
    return 0;
}

MemsetState* memset_module_state(void) {
    return &state;
}

Module* memset_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "memset", &state, memset_init, memset_run,
                      memset_cleanup);
    }
    return &m;
}
