#ifndef MEMORY_H
#define MEMORY_H

/*
 * memory.h — episodic-style record store (binary memory.dat).
 *
 * One of the five stores wired into save_all_stores. Note the
 * naming trap: STM/LTM enum tags here are unrelated to the
 * short_term_memory/long_term_memory modules (AGENTS.md).
 */

#include <stdbool.h>
#include <stdint.h>
#include "module.h"

#define MAX_MEMORIES 256
#define MAX_MEMORY_SIZE 128
#define MEMORY_SHORT_TERM_SIZE 64
#define MEMORY_LONG_TERM_SIZE 192

typedef enum {
    MEMORY_STM = 0,
    MEMORY_LTM = 1
} MemoryType;

typedef struct {
    char content[MAX_MEMORY_SIZE];
    MemoryType type;
    float importance;
    uint32_t timestamp;
    int access_count;
    bool active;
} MemoryItem;

typedef struct {
    MemoryItem items[MAX_MEMORIES];
    int stm_count;
    int ltm_count;
    int consolidation_threshold;
    uint32_t current_time;
} MemoryState;

void memory_init(void* state);
void memory_run(void* state);
void memory_cleanup(void* state);
MemoryState* memory_module_state(void);
Module* memory_module(void);

bool memory_store(MemoryState* mem, const char* content, MemoryType type, float importance);
int memory_save(const MemoryState* mem, const char* filepath);
int memory_load(MemoryState* mem, const char* filepath);
MemoryItem* memory_retrieve(MemoryState* mem, const char* content);
void memory_consolidate(MemoryState* mem);
void memory_forget(MemoryState* mem, int index);
void memory_update_time(MemoryState* mem, uint32_t time);

#endif
