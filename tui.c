#include "tui.h"

#include <string.h>
#include <time.h>

static TUIState tui_state = {0};

static int tui_field(const char* field, size_t size,
                     int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int tui_counts_valid(const TUIState* t) {
    return t->cursor_x >= 0 && t->cursor_x < TUI_WIDTH - 1 &&
           t->cursor_y >= 0 && t->cursor_y < TUI_HEIGHT &&
           (t->bold_mode == 0 || t->bold_mode == 1) &&
           (t->inverse_mode == 0 || t->inverse_mode == 1) &&
           t->last_render >= 0;
}

int tui_clear(TUIState* t) {
    if (!t) return -1;
    for (int y = 0; y < TUI_HEIGHT; y++) {
        memset(t->screen[y], ' ', TUI_WIDTH - 1);
        t->screen[y][TUI_WIDTH - 1] = '\0';
    }
    return 0;
}

void tui_init(void* state) {
    TUIState* t = (TUIState*)state;
    if (!t) return;
    /* Blank screen only: no banner and no render time is
     * invented. */
    memset(t, 0, sizeof(*t));
    tui_clear(t);
}

void tui_run(void* state) {
    /* Ticking renders nothing and reads no other module's
     * state; the old sweep copied knowledge/ai/brain totals
     * onto the screen every tick. */
    (void)state;
}

void tui_cleanup(void* state) {
    tui_init(state);
}

int tui_write_at(TUIState* t, int x, int y, const char* text) {
    if (!t || !text || x < 0 || y < 0 || y >= TUI_HEIGHT ||
        x >= TUI_WIDTH - 1 ||
        strlen(text) > (size_t)(TUI_WIDTH - 1 - x)) {
        return -1;
    }
    memcpy(&t->screen[y][x], text, strlen(text));
    return (int)strlen(text);
}

int tui_draw_box(TUIState* t, int x, int y, int w, int h) {
    if (!t || x < 0 || y < 0 || w < 2 || h < 2 ||
        x + w > TUI_WIDTH - 1 || y + h > TUI_HEIGHT) {
        return -1;
    }
    t->screen[y][x] = '+';
    for (int i = 1; i < w - 1; i++) t->screen[y][x + i] = '-';
    t->screen[y][x + w - 1] = '+';

    for (int i = 1; i < h - 1; i++) {
        t->screen[y + i][x] = '|';
        t->screen[y + i][x + w - 1] = '|';
    }

    t->screen[y + h - 1][x] = '+';
    for (int i = 1; i < w - 1; i++) {
        t->screen[y + h - 1][x + i] = '-';
    }
    t->screen[y + h - 1][x + w - 1] = '+';
    return 0;
}

void tui_refresh(TUIState* t) {
    if (!t) return;
    t->last_render = time(NULL);
}

int tui_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TUIReportMsg)) {
        return -1;
    }
    TUIReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.text[0] == '\0';
    if (!tui_field(payload.text, sizeof(payload.text), 1) ||
        (totals_only && (payload.x != 0 || payload.y != 0)) ||
        (!totals_only &&
         (payload.x < 0 || payload.y < 0 ||
          payload.y >= TUI_HEIGHT ||
          payload.x >= TUI_WIDTH - 1 ||
          strlen(payload.text) >
              (size_t)(TUI_WIDTH - 1 - payload.x))) ||
        payload.cursor_x < 0 ||
        payload.cursor_x >= TUI_WIDTH - 1 ||
        payload.cursor_y < 0 ||
        payload.cursor_y >= TUI_HEIGHT ||
        (payload.bold_mode != 0 && payload.bold_mode != 1) ||
        (payload.inverse_mode != 0 &&
         payload.inverse_mode != 1) ||
        payload.last_render < 0 ||
        !tui_counts_valid(&tui_state)) {
        return -1;
    }
    if (!totals_only &&
        tui_write_at(&tui_state, payload.x, payload.y,
                     payload.text) < 0) {
        return -1;
    }
    tui_state.cursor_x = payload.cursor_x;
    tui_state.cursor_y = payload.cursor_y;
    tui_state.bold_mode = payload.bold_mode;
    tui_state.inverse_mode = payload.inverse_mode;
    tui_state.last_render = (time_t)payload.last_render;
    return 0;
}

TUIState* tui_module_state(void) {
    return &tui_state;
}

Module* tui_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tui", &tui_state, tui_init, tui_run,
                      tui_cleanup);
    }
    return &m;
}
