#include "memory.h"
#include "microkernel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static MemoryState memory_state;

void memory_init(void* state) {
    MemoryState* mem = (MemoryState*)state;
    memset(mem, 0, sizeof(MemoryState));
    mem->consolidation_threshold = 100;
    mem->current_time = 0;
}

void memory_run(void* state) {
    MemoryState* mem = (MemoryState*)state;
    SystemContext* ctx = agi_context();
    if (!mem || !ctx) return;

    mem->current_time++;

    if (mem->current_time % mem->consolidation_threshold == 0) {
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
    for (int i = 0; i < MAX_MEMORIES; i++) {
        if (!mem->items[i].active) {
            strncpy(mem->items[i].content, content, MAX_MEMORY_SIZE - 1);
            mem->items[i].content[MAX_MEMORY_SIZE - 1] = '\0';
            mem->items[i].type = type;
            mem->items[i].importance = importance;
            mem->items[i].timestamp = mem->current_time;
            mem->items[i].access_count = 0;
            mem->items[i].active = true;

            if (type == MEMORY_STM) {
                mem->stm_count++;
            } else {
                mem->ltm_count++;
            }
            return true;
        }
    }
    return false;
}

MemoryItem* memory_retrieve(MemoryState* mem, const char* content) {
    for (int i = 0; i < MAX_MEMORIES; i++) {
        if (mem->items[i].active && strstr(mem->items[i].content, content) != NULL) {
            mem->items[i].access_count++;
            return &mem->items[i];
        }
    }
    return NULL;
}

void memory_consolidate(MemoryState* mem) {
    for (int i = 0; i < MAX_MEMORIES; i++) {
        if (mem->items[i].active && mem->items[i].type == MEMORY_STM &&
            mem->items[i].importance > 0.7f) {
            mem->items[i].type = MEMORY_LTM;
            mem->stm_count--;
            mem->ltm_count++;
        }
    }
}

void memory_forget(MemoryState* mem, int index) {
    if (index >= 0 && index < MAX_MEMORIES && mem->items[index].active) {
        if (mem->items[index].type == MEMORY_STM) {
            mem->stm_count--;
        } else {
            mem->ltm_count--;
        }
        memset(&mem->items[index], 0, sizeof(MemoryItem));
    }
}

void memory_update_time(MemoryState* mem, uint32_t time) {
    mem->current_time = time;
}
