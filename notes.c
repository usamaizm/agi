#include "notes.h"
#include "knowledge.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static NotesState notes_state = {0};

void notes_init(void* state) {
    NotesState* n = (NotesState*)state;
    n->note_count = 0;
    n->current_note_index = 0;
    n->last_update = time(NULL);
    n->milestone_logged = 0;

    notes_add(n, "System initialized - ready to learn and grow", 0.8f);
}

void notes_add(NotesState* n, const char* content, float importance) {
    if (!n || !content) return;
    if (n->note_count >= MAX_NOTES) {
        for (int i = 0; i < MAX_NOTES - 1; i++) {
            n->notes[i] = n->notes[i + 1];
        }
        n->note_count = MAX_NOTES - 1;
    }

    strncpy(n->notes[n->note_count].content, content, MAX_NOTE_LENGTH - 1);
    n->notes[n->note_count].content[MAX_NOTE_LENGTH - 1] = '\0';
    n->notes[n->note_count].timestamp = time(NULL);
    n->notes[n->note_count].importance = importance;
    n->notes[n->note_count].tag_count = 0;
    n->note_count++;
    n->current_note_index = n->note_count - 1;
}

const char* notes_get_latest(NotesState* n) {
    if (!n || n->note_count == 0) return NULL;
    return n->notes[n->note_count - 1].content;
}

void notes_tag(NotesState* n, const char* tag) {
    if (!n || !tag || n->note_count == 0) return;
    if (n->notes[n->note_count - 1].tag_count >= 4) return;

    strncpy(n->notes[n->note_count - 1].tags[n->notes[n->note_count - 1].tag_count], tag, 31);
    n->notes[n->note_count - 1].tags[n->notes[n->note_count - 1].tag_count][31] = '\0';
    n->notes[n->note_count - 1].tag_count++;
}

void notes_run(void* state) {
    NotesState* n = (NotesState*)state;
    KnowledgeState* k = knowledge_module_state();
    if (!n) return;

    /* Notes are recorded from explicit milestones, never random scheduler ticks. */
    if (k && k->fact_count == 1 && !n->milestone_logged) {
        notes_add(n, "First knowledge acquired - the beginning of learning", 1.0f);
        notes_tag(n, "milestone");
        n->milestone_logged = 1;
    }
    n->last_update = time(NULL);
}

void notes_cleanup(void* state) {
    NotesState* n = (NotesState*)state;
    if (n) {
        printf("[Notes] Total notes: %d\n", n->note_count);
        if (n->note_count > 0) {
            printf("[Notes] Latest: %s\n", n->notes[n->note_count - 1].content);
        }
    }
}

NotesState* notes_module_state(void) {
    return &notes_state;
}

Module* notes_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "notes", &notes_state, notes_init, notes_run, notes_cleanup);
    }
    return &m;
}