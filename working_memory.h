#ifndef WORKING_MEMORY_H
#define WORKING_MEMORY_H

#include "module.h"

#define WM_MAX_CHUNKS 9
#define WM_CHUNK_NAME_MAX 48
#define WM_PHONO_LOOP_SIZE 4
#define WM_VISUO_SIZE 4
#define WM_EP_BUF_SIZE 2

typedef enum {
    WM_REHEARSAL_NONE,
    WM_REHEARSAL_ARTICULATORY,
    WM_REHEARSAL_ELABORATIVE
} WMRehearsalType;

typedef struct {
    char name[WM_CHUNK_NAME_MAX];
    float activation;
    float decay_rate;
    long last_accessed;
    int access_count;
    WMRehearsalType rehearsal;
    char sub_chunks[3][WM_CHUNK_NAME_MAX];
    int sub_count;
} WMChunk;

typedef struct {
    WMChunk chunks[WM_MAX_CHUNKS];
    int chunk_count;
    int central_executive_load;

    char phonological_loop[WM_PHONO_LOOP_SIZE][32];
    int phono_count;

    char visuospatial[WM_VISUO_SIZE][32];
    int visuo_count;

    char episodic_buffer[WM_EP_BUF_SIZE][64];
    int ep_buf_count;

    long last_rehearsal;
    int total_chunks_processed;
    float avg_activation;
    float decay_global;
} WorkingMemory;

void working_memory_init(void* state);
void working_memory_run(void* state);
void working_memory_cleanup(void* state);

int wm_add_chunk(WorkingMemory* wm, const char* name, float initial_activation);
int wm_add_phonological(WorkingMemory* wm, const char* item);
int wm_add_visuospatial(WorkingMemory* wm, const char* item);
int wm_add_episodic_buffer(WorkingMemory* wm, const char* item);
int wm_focus(WorkingMemory* wm, const char* name);
void wm_rehearse(WorkingMemory* wm);
void wm_decay(WorkingMemory* wm);
void wm_chunk_items(WorkingMemory* wm, const char* name, const char* sub1, const char* sub2, const char* sub3);
const char* wm_get_most_active(WorkingMemory* wm);
int wm_count(WorkingMemory* wm);
float wm_get_load(WorkingMemory* wm);

WorkingMemory* working_memory_module_state(void);
Module* working_memory_module(void);

#endif
