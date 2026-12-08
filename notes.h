#ifndef NOTES_H
#define NOTES_H

#include "module.h"
#include <time.h>

#define MAX_NOTES 64
#define MAX_NOTE_LENGTH 256

typedef struct {
    char content[MAX_NOTE_LENGTH];
    time_t timestamp;
    float importance;
    char tags[4][32]; 
    int tag_count;
} Note;

typedef struct {
    Note notes[MAX_NOTES];
    int note_count;
    int current_note_index;
    time_t last_update;
    int milestone_logged;
} NotesState;

void notes_init(void* state);
void notes_run(void* state);
void notes_cleanup(void* state);

void notes_add(NotesState* n, const char* content, float importance);
const char* notes_get_latest(NotesState* n);
void notes_tag(NotesState* n, const char* tag);

NotesState* notes_module_state(void);
Module* notes_module(void);

#endif