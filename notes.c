#include "notes.h"
#include "knowledge.h"
#include "reasoning.h"
#include "goal.h"
#include <stdio.h>
#include <stdlib.h>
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
    SystemContext* ctx = agi_context();
    if (!n || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    ReasoningState* r = reasoning_module_state();
    GoalState* g = goal_module_state();

    if (rand() % 100 < 5) {
        char note[MAX_NOTE_LENGTH];
        float importance = 0.5f;

        if (k && k->fact_count > 0 && k->fact_count % 10 == 0) {
            snprintf(note, MAX_NOTE_LENGTH, "Knowledge milestone: %d facts learned", k->fact_count);
            importance = 0.8f;
            notes_add(n, note, importance);
            notes_tag(n, "knowledge");
        }
        else if (r && r->conclusion_count > 0 && r->conclusion_count % 5 == 0) {
            snprintf(note, MAX_NOTE_LENGTH, "Reasoning milestone: %d conclusions drawn", r->conclusion_count);
            importance = 0.7f;
            notes_add(n, note, importance);
            notes_tag(n, "reasoning");
        }
        else if (g && g->goal_count > 0) {
            float avg_progress = 0.0f;
            for (int i = 0; i < g->goal_count; i++) {
                avg_progress += g->goals[i].progress;
            }
            avg_progress /= g->goal_count;

            if (avg_progress > 0.8f) {
                snprintf(note, MAX_NOTE_LENGTH, "Goal achievement: %.0f%% progress", avg_progress * 100);
                importance = 0.9f;
                notes_add(n, note, importance);
                notes_tag(n, "goal");
            }
        }
        else {
            snprintf(note, MAX_NOTE_LENGTH, "Processing tick %d - system operational", ctx->tick);
            importance = 0.4f;
            notes_add(n, note, importance);
        }
    }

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