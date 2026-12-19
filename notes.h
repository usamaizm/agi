#ifndef NOTES_H
#define NOTES_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Appends exactly: empty/over-long content, non-finite or
 * out-of-range importance, and a full table are a no-op;
 * the oldest note is never evicted to make room. */
void notes_add(NotesState* n, const char* content, float importance);
const char* notes_get_latest(NotesState* n);
/* Tags the latest note exactly; empty/over-long/duplicate
 * tags and a full tag list are a no-op. */
void notes_tag(NotesState* n, const char* tag);

/* Binary MSG_NOTIFY payload for notes_handle_message: one
 * producer-reported note to append exactly, untagged. */
typedef struct {
    char content[192]; /* nonempty, zero-padded */
    float importance;  /* finite, 0..1 */
    int64_t timestamp; /* >= 0, producer-reported seconds */
} NotesAppendMsg;

/* Real handler (dummy-handler tranche 17): MSG_NOTIFY
 * NotesAppendMsg appends the producer-reported note
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int notes_handle_message(const Message* msg);

NotesState* notes_module_state(void);
Module* notes_module(void);

#endif
