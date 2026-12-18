#ifndef MEMORY_H
#define MEMORY_H

/*
 * memory.h — episodic-style record store (binary memory.dat).
 *
 * One of the five stores wired into save_all_stores. Note the
 * naming trap: STM/LTM enum tags here are unrelated to the
 * short_term_memory/long_term_memory modules (AGENTS.md).
 *
 * On-disk format is versioned text (design §6.2): v2 ("AGI_MEMORY 2")
 * adds wall_time (wall clock, for cross-store ordering) and
 * source_assertion_id (the canonical assertion a verbatim record
 * cites, -1 = none). The loader still accepts v1 files, defaulting
 * the new fields to 0 / -1. wall_time is never compared to the cycle
 * timestamp: the two clocks are labeled and never compared.
 */

#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include "module.h"
#include "port.h"
#include "error.h"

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
    uint32_t timestamp; /* cycle stamp (memory_run clock), not wall time */
    int access_count;
    bool active;
    time_t wall_time;            /* wall clock at store time (v2) */
    int64_t source_assertion_id; /* canonical assertion cited, -1 = none (v2) */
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
/* Store a verbatim record citing a canonical assertion (its id must
 * be a real assertion id, > 0). The link is what the retraction path
 * uses: when the assertion is retracted, the record is forgotten. */
bool memory_store_with_assertion(MemoryState* mem, const char* content,
                                MemoryType type, float importance,
                                int64_t assertion_id);
agi_status memory_save(const MemoryState* mem, const char* filepath);
agi_status memory_load(MemoryState* mem, const char* filepath);
MemoryItem* memory_retrieve(MemoryState* mem, const char* content);
void memory_consolidate(MemoryState* mem);
void memory_forget(MemoryState* mem, int index);
/* Forget every active item citing assertion_id; returns how many
 * were forgotten. Only ever deletes verbatim memory items, never
 * canonical assertions. */
int memory_forget_by_assertion(MemoryState* mem, int64_t assertion_id);
/* Retraction-hook callback (design §5): forgets verbatim items
 * citing the retracted assertion, on the module singleton. Installed
 * by main.c after state_manager_bind. */
void memory_retraction_forget(int64_t assertion_id);
void memory_update_time(MemoryState* mem, uint32_t time);

/* Real handler (dummy-handler tranche 2): MSG_NOTIFY with a
 * NUL-terminated text record stores it short-term at neutral
 * importance 0.5 (the episodic handler's significance precedent;
 * no outcome is scored here). Re-storing identical content updates
 * the existing item, per memory_store. Any other type/payload, or
 * a full store, is rejected (-1) with state untouched. */
int memory_handle_message(const Message* msg);

#endif
