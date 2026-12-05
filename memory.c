#include "memory.h"
#include "microkernel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

static MemoryState memory_state;

void memory_init(void* state) {
    MemoryState* mem = (MemoryState*)state;
    if (!mem) return;
    memset(mem, 0, sizeof(*mem));
    mem->consolidation_threshold = 100;
    mem->current_time = 0;
}

void memory_run(void* state) {
    MemoryState* mem = (MemoryState*)state;
    if (!mem || mem->consolidation_threshold <= 0) return;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    ++mem->current_time;
    if (mem->current_time % (uint32_t)mem->consolidation_threshold == 0) {
        memory_consolidate(mem);
    }
}

void memory_cleanup(void* state) {
    (void)state;
    printf("[Memory] Module cleaned up\n");
}

MemoryState* memory_module_state(void) {
    return &memory_state;
}

Module* memory_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "memory", &memory_state, memory_init, memory_run, memory_cleanup);
    }
    return &m;
}

bool memory_store(MemoryState* mem, const char* content, MemoryType type, float importance) {
    if (!mem || !content || content[0] == '\0' ||
        (type != MEMORY_STM && type != MEMORY_LTM) || !isfinite(importance)) {
        return false;
    }

    if (importance < 0.0f) importance = 0.0f;
    if (importance > 1.0f) importance = 1.0f;

    char normalized[MAX_MEMORY_SIZE];
    strncpy(normalized, content, sizeof(normalized) - 1);
    normalized[sizeof(normalized) - 1] = '\0';

    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (!item->active || strcmp(item->content, normalized) != 0) continue;

        if (item->type != type) {
            if (item->type == MEMORY_STM) --mem->stm_count;
            else --mem->ltm_count;
            if (type == MEMORY_STM) ++mem->stm_count;
            else ++mem->ltm_count;
        }
        item->type = type;
        item->importance = importance;
        item->timestamp = mem->current_time;
        return true;
    }

    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (item->active) continue;

        memcpy(item->content, normalized, sizeof(item->content));
        item->type = type;
        item->importance = importance;
        item->timestamp = mem->current_time;
        item->access_count = 0;
        item->active = true;

        if (type == MEMORY_STM) ++mem->stm_count;
        else ++mem->ltm_count;
        return true;
    }
    return false;
}

MemoryItem* memory_retrieve(MemoryState* mem, const char* content) {
    if (!mem || !content || content[0] == '\0') return NULL;
    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (item->active && strstr(item->content, content) != NULL) {
            if (item->access_count < INT_MAX) ++item->access_count;
            return item;
        }
    }
    return NULL;
}

void memory_consolidate(MemoryState* mem) {
    if (!mem) return;
    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (item->active && item->type == MEMORY_STM && item->importance > 0.7f) {
            item->type = MEMORY_LTM;
            if (mem->stm_count > 0) --mem->stm_count;
            ++mem->ltm_count;
        }
    }
}

void memory_forget(MemoryState* mem, int index) {
    if (!mem || index < 0 || index >= MAX_MEMORIES || !mem->items[index].active) return;
    if (mem->items[index].type == MEMORY_STM) {
        if (mem->stm_count > 0) --mem->stm_count;
    } else if (mem->ltm_count > 0) {
        --mem->ltm_count;
    }
    memset(&mem->items[index], 0, sizeof(MemoryItem));
}

void memory_update_time(MemoryState* mem, uint32_t time_value) {
    if (mem) mem->current_time = time_value;
}
