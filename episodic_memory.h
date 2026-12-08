#ifndef EPISODIC_MEMORY_H
#define EPISODIC_MEMORY_H

/*
 * episodic_memory.h — bounded episodic store: timestamped events.
 *
 * Up to 128 episodes with significance, recall counts, and
 * consolidation state; record/recall/consolidate API. Episodes are
 * one of the six stores persisted on save (docs/PERSISTENCE.md).
 */

#include "module.h"
#include <time.h>
#include "port.h"

#define EPISODIC_MEMORY_MAX_EPISODES 128
#define EPISODIC_MEMORY_TEXT_MAX 128
#define EPISODIC_RECALL_MAX 8

typedef struct {
    int id;
    char source[32];
    char event[EPISODIC_MEMORY_TEXT_MAX];
    float significance;
    float base_significance;
    time_t timestamp;
    int recall_count;
    time_t last_recalled;
} EpisodicMemoryEntry;

typedef struct {
    EpisodicMemoryEntry episodes[EPISODIC_MEMORY_MAX_EPISODES];
    int episode_count;
    int next_id;
    int total_recalls;
    int consolidated_count;
    time_t last_consolidation;
} EpisodicMemoryState;

void episodic_memory_init(void* state);
void episodic_memory_run(void* state);
void episodic_memory_cleanup(void* state);
int episodic_memory_handle_message(const Message* msg);

int episodic_memory_record(EpisodicMemoryState* em, const char* source, const char* event, float significance);
const EpisodicMemoryEntry* episodic_memory_latest(EpisodicMemoryState* em);
int episodic_memory_count(EpisodicMemoryState* em);

/* Recall APIs return stable public episode IDs, never array positions. */
int episodic_memory_recall_by_similarity(EpisodicMemoryState* em, const char* query, int* out_ids, int max_results);
int episodic_memory_recall_temporal_cluster(EpisodicMemoryState* em, long time_window, int* out_ids, int max_results);
void episodic_memory_consolidate(EpisodicMemoryState* em);
void episodic_memory_forget(EpisodicMemoryState* em, float threshold);
int episodic_memory_replay(EpisodicMemoryState* em, char* out_text, int out_size);
const EpisodicMemoryEntry* episodic_memory_get(EpisodicMemoryState* em, int id);

EpisodicMemoryState* episodic_memory_module_state(void);
Module* episodic_memory_module(void);

#endif
