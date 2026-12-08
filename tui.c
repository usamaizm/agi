#include "tui.h"
#include "knowledge.h"
#include "ai.h"
#include "brain.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static TUIState tui_state = {0};

void tui_init(void* state) {
    TUIState* t = (TUIState*)state;
    tui_clear(t);
    t->cursor_x = 0;
    t->cursor_y = 0;
    t->bold_mode = 0;
    t->inverse_mode = 0;
    t->last_render = time(NULL);

    tui_write_at(t, 0, 0, "=== AGI TUI v0.1.0 ===");
    tui_write_at(t, 0, 1, "===================");
}

int tui_clear(TUIState* t) {
    if (!t) return -1;
    for (int y = 0; y < TUI_HEIGHT; y++) {
        for (int x = 0; x < TUI_WIDTH; x++) {
            t->screen[y][x] = ' ';
        }
        t->screen[y][TUI_WIDTH - 1] = '\0';
    }
    return 0;
}

int tui_write_at(TUIState* t, int x, int y, const char* text) {
    if (!t || !text || x < 0 || y < 0 || y >= TUI_HEIGHT) return -1;
    
    int i = 0;
    while (text[i] && x + i < TUI_WIDTH - 1) {
        t->screen[y][x + i] = text[i];
        i++;
    }
    return i;
}

int tui_draw_box(TUIState* t, int x, int y, int w, int h) {
    if (!t || w < 2 || h < 2) return -1;
    
    
    t->screen[y][x] = '+';
    for (int i = 1; i < w - 1; i++) t->screen[y][x + i] = '-';
    t->screen[y][x + w - 1] = '+';
    
    
    for (int i = 1; i < h - 1; i++) {
        t->screen[y + i][x] = '|';
        t->screen[y + i][x + w - 1] = '|';
    }
    
    
    t->screen[y + h - 1][x] = '+';
    for (int i = 1; i < w - 1; i++) t->screen[y + h - 1][x + i] = '-';
    t->screen[y + h - 1][x + w - 1] = '+';
    
    return 0;
}

void tui_refresh(TUIState* t) {
    if (!t) return;
    t->last_render = time(NULL);
}

void tui_run(void* state) {
    TUIState* t = (TUIState*)state;
    SystemContext* ctx = agi_context();
    if (!t || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    BrainState* b = brain_module_state();

    
    char line[TUI_WIDTH];
    
    if (k) {
        snprintf(line, TUI_WIDTH, "Knowledge: %d facts", k->fact_count);
        tui_write_at(t, 0, 3, line);
    }
    
    if (ai) {
        snprintf(line, TUI_WIDTH, "AI: %d iter, error: %.3f", ai->training_iterations, ai->total_error);
        tui_write_at(t, 0, 4, line);
    }
    
    if (b) {
        snprintf(line, TUI_WIDTH, "Brain: activity %.2f", b->global_activity);
        tui_write_at(t, 0, 5, line);
    }

    tui_refresh(t);
}

void tui_cleanup(void* state) {
    TUIState* t = (TUIState*)state;
    if (t) {
        printf("[TUI] Last render: %" PRIdMAX "\n", (intmax_t)t->last_render);
    }
}

TUIState* tui_module_state(void) {
    return &tui_state;
}

Module* tui_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tui", &tui_state, tui_init, tui_run, tui_cleanup);
    }
    return &m;
}