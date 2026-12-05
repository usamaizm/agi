#include "short_term_memory.h"
#include "long_term_memory.h"
#include "memory_safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static stm_state state;

void stm_init(int capacity) {
    if (capacity < 1) capacity = STM_DEFAULT_CAPACITY;
    memset(&state, 0, sizeof(state));
    state.capacity = capacity;
    state.slots = (resource**)calloc((size_t)capacity, sizeof(resource*));
    state.entries = (stm_entry*)calloc((size_t)capacity, sizeof(stm_entry));
}

static int find_slot(uint32_t id) {
    for (int i = 0; i < state.count; i++) {
        if (state.entries[i].id == id)
            return i;
    }
    return -1;
}

resource* stm_get(uint32_t id) {
    int idx = find_slot(id);
    if (idx >= 0) {
        state.entries[idx].last_access = (uint64_t)time(NULL);
        state.hits++;
        return state.slots[idx];
    }
    state.misses++;
    resource* r = ltm_load(id);
    if (r) stm_put(r);
    return r;
}

int stm_put(resource* r) {
    if (!r) return -1;
    int idx = find_slot(r->id);
    if (idx >= 0) {
        if (state.slots[idx] != r) {
            resource_free(state.slots[idx]);
            state.slots[idx] = r;
        }
        state.entries[idx].last_access = (uint64_t)time(NULL);
        return 0;
    }
    if (state.count >= state.capacity) {
        stm_evict();
    }
    idx = state.count++;
    state.slots[idx] = r;
    state.entries[idx].id = r->id;
    state.entries[idx].last_access = (uint64_t)time(NULL);
    return 0;
}

void stm_evict(void) {
    if (state.count == 0) return;
    int oldest = 0;
    uint64_t oldest_time = state.entries[0].last_access;
    for (int i = 1; i < state.count; i++) {
        if (state.entries[i].last_access < oldest_time) {
            oldest_time = state.entries[i].last_access;
            oldest = i;
        }
    }
    resource* r = state.slots[oldest];
    if (r) {
        ltm_store(r);
        state.evictions++;
    }
    state.slots[oldest] = state.slots[--state.count];
    state.entries[oldest] = state.entries[state.count];
}

void stm_flush(void) {
    for (int i = 0; i < state.count; i++) {
        if (state.slots[i])
            ltm_store(state.slots[i]);
    }
    state.count = 0;
}

stm_state* stm_get_state(void) {
    return &state;
}

void stm_close(void) {
    stm_flush();
    for (int i = 0; i < state.count; i++) {
        resource_free(state.slots[i]);
    }
    free(state.slots);
    free(state.entries);
    memset(&state, 0, sizeof(state));
}
