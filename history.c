#include "history.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include "memory_safety.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static HistoryState history_state = {0};

void history_init(void* state) {
    HistoryState* h = (HistoryState*)state;
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->session_start = time(NULL);
    h->memory_strength = 0.0f;  /* unmeasured until a producer reports */
}

static int append_event(HistoryState* h, time_t timestamp, EventType type,
                        const char* description, float value, int module_id) {
    if (!h || !description || description[0] == '\0' ||
        strlen(description) >= HISTORY_TEXT_MAX ||
        type < EVENT_THOUGHT || type > EVENT_IMPROVEMENT ||
        !isfinite(value) || module_id < 0 || timestamp < 0 ||
        h->event_count >= MAX_HISTORY_EVENTS) {
        return -1;
    }
    HistoryEvent* evt = &h->events[h->event_count];
    memset(evt, 0, sizeof(*evt));
    evt->timestamp = timestamp;
    evt->type = type;
    safe_strcpy(evt->description, description, sizeof(evt->description));
    evt->value = value;
    evt->source_module = module_id;
    h->event_count++;
    h->current_index = h->event_count;
    switch (type) {
        case EVENT_THOUGHT: h->total_thoughts++; break;
        case EVENT_ACTION: h->total_actions++; break;
        case EVENT_LEARNED: h->total_learnings++; break;
        default: break;
    }
    return 0;
}

void history_record(HistoryState* h, EventType type, const char* description, float value, int module_id) {
    (void)append_event(h, time(NULL), type, description, value, module_id);
}

const char* history_get_recent(HistoryState* h, int count) {
    if (!h || h->event_count == 0 || count <= 0) return NULL;
    static char result[256];
    result[0] = '\0';
    size_t used = 0;

    int actual_count = (count > h->event_count) ? h->event_count : count;
    int start_idx = h->event_count - actual_count;
    for (int i = start_idx; i < h->event_count; i++) {
        const char* desc = h->events[i].description;
        size_t need = strlen(desc) + (used > 0 ? 3 : 0);
        if (used + need >= sizeof(result)) break;
        if (used > 0) {
            memcpy(result + used, " | ", 3);
            used += 3;
        }
        memcpy(result + used, desc, strlen(desc) + 1);
        used += strlen(desc);
    }
    return result;
}

void history_search(HistoryState* h, const char* keyword) {
    if (!h || !keyword) return;
    printf("[History] Search results for '%s':\n", keyword);
    for (int i = 0; i < h->event_count; i++) {
        if (strstr(h->events[i].description, keyword)) {
            const char* when = ctime(&h->events[i].timestamp);
            printf("  - [%s] %s (value: %.2f)\n",
                   when ? when : "unknown time",
                   h->events[i].description,
                   h->events[i].value);
        }
    }
}

float history_get_significance(HistoryState* h) {
    if (!h) return 0.0f;
    float significance = 0.0f;
    int count = 0;
    for (int i = 0; i < h->event_count; i++) {
        if (h->events[i].type == EVENT_LEARNED ||
            h->events[i].type == EVENT_IMPROVEMENT) {
            significance += h->events[i].value;
            count++;
        }
    }
    return count > 0 ? significance / (float)count : 0.0f;
}

void history_run(void* state) {
    /* No synthesized events, no memory-strength decay: history
     * records only what a producer actually reports. */
    (void)state;
}

void history_cleanup(void* state) {
    HistoryState* h = (HistoryState*)state;
    if (h) {
        printf("[History] Total events: %d, Thoughts: %ld, Actions: %ld, Learnings: %ld\n",
               h->event_count, h->total_thoughts, h->total_actions, h->total_learnings);
        printf("[History] Session duration: %ld seconds\n", (long)(time(NULL) - h->session_start));
    }
}

static int history_cmd_text(const char* field) {
    const char* nul = memchr(field, '\0', HISTORY_TEXT_MAX);
    if (!nul || nul == field) return 0;
    for (const char* p = nul + 1; p < field + HISTORY_TEXT_MAX; p++)
        if (*p != '\0') return 0;
    return 1;
}
int history_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(HistoryCmdMsg)) return -1;
        HistoryCmdMsg cmd; memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != HISTORY_CMD_MAGIC || msg->is_remote) return -1;
        int result = -1; const char* text = NULL;
        if (history_cmd_text(cmd.text)) {
            if (cmd.op == HISTORY_CMD_RECORD) {
                result = append_event(&history_state, time(NULL), (EventType)cmd.type,
                                      cmd.text, cmd.value, cmd.source_module);
                if (result == 0) text = cmd.text;
            } else if (cmd.op == HISTORY_CMD_SEARCH) {
                for (int i = 0; i < history_state.event_count; i++)
                    if (strstr(history_state.events[i].description, cmd.text)) {
                        result = 0; text = history_state.events[i].description; break;
                    }
            } else if (cmd.op == HISTORY_CMD_SIGNIFICANCE) {
                for (int i = 0; i < history_state.event_count; i++)
                    if (history_state.events[i].type == EVENT_LEARNED ||
                        history_state.events[i].type == EVENT_IMPROVEMENT) {
                        result = 0; text = history_state.events[i].description; break;
                    }
            }
        }
        proto_reply_module("history", msg, cmd.op, result,
                           history_state.event_count, 0, text);
        return result;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HistoryEventMsg)) {
        return -1;
    }
    HistoryEventMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    const char* nul = memchr(payload.description, '\0', HISTORY_TEXT_MAX);
    if (!nul || nul == payload.description) return -1;
    for (const char* p = nul + 1;
         p < payload.description + HISTORY_TEXT_MAX; p++) {
        if (*p != '\0') return -1;
    }
    return append_event(&history_state, (time_t)payload.timestamp,
                        (EventType)payload.type, payload.description,
                        payload.value, payload.source_module);
}

HistoryState* history_module_state(void) {
    return &history_state;
}

Module* history_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "history", &history_state, history_init, history_run, history_cleanup);
    }
    return &m;
}
