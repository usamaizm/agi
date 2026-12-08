#ifndef TUI_H
#define TUI_H

#include "module.h"
#include <time.h>

#define TUI_WIDTH 80
#define TUI_HEIGHT 24

typedef struct {
    char screen[TUI_HEIGHT][TUI_WIDTH];
    int cursor_x;
    int cursor_y;
    int bold_mode;
    int inverse_mode;
    time_t last_render;
} TUIState;

void tui_init(void* state);
void tui_run(void* state);
void tui_cleanup(void* state);

int tui_clear(TUIState* t);
int tui_write_at(TUIState* t, int x, int y, const char* text);
int tui_draw_box(TUIState* t, int x, int y, int w, int h);
void tui_refresh(TUIState* t);

TUIState* tui_module_state(void);
Module* tui_module(void);

#endif