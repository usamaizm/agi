#ifndef TUI_H
#define TUI_H

#include "module.h"
#include "port.h"
#include <time.h>

#define TUI_WIDTH 80
#define TUI_HEIGHT 24

typedef struct {
    char screen[TUI_HEIGHT][TUI_WIDTH];
    int cursor_x;
    int cursor_y;
    int bold_mode;
    int inverse_mode;
    time_t last_render; /* 0 = unreported */
} TUIState;

void tui_init(void* state);
void tui_run(void* state);
void tui_cleanup(void* state);

int tui_clear(TUIState* t);
/* Write exactly: text that does not fit whole on the row
 * rejects instead of truncating. Returns bytes written. */
int tui_write_at(TUIState* t, int x, int y, const char* text);
/* Draw exactly inside the screen; a box reaching outside
 * rejects with the screen untouched instead of writing
 * past its end. */
int tui_draw_box(TUIState* t, int x, int y, int w, int h);
/* Explicit refresh stamps the real current time. Ticking
 * renders nothing and reads no other module's state. */
void tui_refresh(TUIState* t);

/* Binary MSG_NOTIFY payload: writes the producer-reported
 * text at x/y exactly with cursor/mode/render totals.
 * Text is zero-padded; empty text is a totals-only report
 * and then x and y must be 0. Cursor stays on screen,
 * modes are exactly 0 or 1, last_render >= 0. The rest of
 * the screen is unreported and untouched; nothing is
 * rendered by message. */
typedef struct {
    char text[64];
    int32_t x;
    int32_t y;
    int32_t cursor_x;
    int32_t cursor_y;
    int32_t bold_mode;
    int32_t inverse_mode;
    int64_t last_render;
} TUIReportMsg;

/* Real handler (dummy-handler tranche 40): MSG_NOTIFY
 * TUIReportMsg writes the producer-reported text exactly.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int tui_handle_message(const Message* msg);

TUIState* tui_module_state(void);
Module* tui_module(void);

#endif
