#include "attention.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <limits.h>

#define SALIENCE_NOVELTY_WEIGHT 0.3f
#define SALIENCE_RELEVANCE_WEIGHT 0.4f
#define SALIENCE_URGENCY_WEIGHT 0.3f
#define SPOTLIGHT_THRESHOLD 0.5f

static AttentionState attention_state = {0};

void attention_init(void* state) {
    AttentionState* a = (AttentionState*)state;
    if (!a) return;
    memset(a, 0, sizeof(*a));
    a->item_count = 0;
    a->current_focus = -1;
    a->current_attention_span = 1.0f;
    a->attention_decay = 0.95f;
    a->inhibition_factor = 0.2f;
    a->total_shifts = 0;

    a->focus_levels[0] = 1.0f;
    a->focus_levels[1] = 0.75f;
    a->focus_levels[2] = 0.5f;
    a->focus_levels[3] = 0.25f;
}

void attention_run(void* state) {
    AttentionState* a = (AttentionState*)state;
    if (!a) return;

    if (a->item_count < 0 || a->item_count > MAX_ATTENTION_ITEMS) return;
    if (a->current_focus < -1 || a->current_focus >= a->item_count)
        a->current_focus = -1;
    if (!isfinite(a->attention_decay))
        a->attention_decay = 0.95f;
    a->attention_decay = fminf(1.0f, fmaxf(0.0f, a->attention_decay));
    if (!isfinite(a->inhibition_factor))
        a->inhibition_factor = 0.2f;
    a->inhibition_factor = fminf(1.0f, fmaxf(0.0f, a->inhibition_factor));
    if (!isfinite(a->current_attention_span))
        a->current_attention_span = 1.0f;
    /* No fabricated drift: the attention span does not decay by
     * ticking and focus_count is not incremented for time merely
     * passing. Salience is recomputed from recorded item fields
     * only; span changes through explicit focus/shift/degrade. */
    for (int i = 0; i < a->item_count; i++) attention_compute_salience(a, i);
    /* Focus changes are evidence-driven and deterministic, never random. */
    (void)attention_select_next(a);
}

void attention_cleanup(void* state) {
    AttentionState* a = (AttentionState*)state;
    if (a) {
        printf("[Attention] Total items tracked: %d, Focus shifts: %d\n",
               a->item_count, a->total_shifts);
    }
}

int attention_focus(AttentionState* a, const char* target, float priority) {
    if (!a || !target || target[0] == '\0' ||
        strlen(target) >= sizeof(a->items[0].target) || !isfinite(priority) ||
        a->item_count < 0 || a->item_count > MAX_ATTENTION_ITEMS) return -1;
    priority = fminf(1.0f, fmaxf(0.0f, priority));

    for (int i = 0; i < a->item_count; i++) {
        if (strcmp(a->items[i].target, target) == 0) {
            if (a->current_focus != i) {
                a->current_focus = i;
                a->total_shifts++;
                a->last_shift = time(NULL);
            }
            a->items[i].priority = priority;
            a->items[i].relevance = priority;
            a->items[i].last_focused = time(NULL);
            attention_compute_salience(a, i);
            return i;
        }
    }

    if (a->item_count >= MAX_ATTENTION_ITEMS) return -1;

    AttentionItem* item = &a->items[a->item_count++];
    memset(item, 0, sizeof(*item));
    safe_strcpy(item->target, target, sizeof(item->target));
    item->priority = priority;
    item->salience = priority;
    item->novelty = 0.5f;
    item->relevance = priority;
    item->urgency = 0.3f;
    item->last_focused = time(NULL);
    item->mode = ATTN_TOP_DOWN;

    a->current_focus = a->item_count - 1;
    a->current_attention_span = 1.0f;
    a->last_shift = time(NULL);
    a->total_shifts++;
    attention_compute_salience(a, a->current_focus);
    return a->current_focus;
}

int attention_shift(AttentionState* a, const char* new_target) {
    if (!a || !new_target) return -1;

    for (int i = 0; i < a->item_count; i++) {
        if (strcmp(a->items[i].target, new_target) == 0) {
            a->current_focus = i;
            a->current_attention_span = a->focus_levels[0];
            a->total_shifts++;
            return 0;
        }
    }
    return attention_focus(a, new_target, 0.5f);
}

void attention_degrade(AttentionState* a, float amount) {
    if (!a || !isfinite(amount) || amount < 0.0f ||
        !isfinite(a->current_attention_span)) return;
    a->current_attention_span -= amount;
    if (a->current_attention_span < 0.0f) a->current_attention_span = 0.0f;
}

float attention_get_current(AttentionState* a) {
    if (!a) return 0.0f;
    return a->current_attention_span;
}

void attention_compute_salience(AttentionState* a, int index) {
    if (!a || index < 0 || index >= a->item_count) return;
    AttentionItem* item = &a->items[index];
    if (!isfinite(item->novelty)) item->novelty = 0.0f;
    if (!isfinite(item->relevance)) item->relevance = 0.0f;
    if (!isfinite(item->urgency)) item->urgency = 0.0f;
    item->novelty = fminf(1.0f, fmaxf(0.0f, item->novelty));
    item->relevance = fminf(1.0f, fmaxf(0.0f, item->relevance));
    item->urgency = fminf(1.0f, fmaxf(0.0f, item->urgency));
    item->salience = SALIENCE_NOVELTY_WEIGHT * item->novelty +
                     SALIENCE_RELEVANCE_WEIGHT * item->relevance +
                     SALIENCE_URGENCY_WEIGHT * item->urgency;
}

int attention_get_spotlight(AttentionState* a, const char** out_targets, int max_targets) {
    if (!a || !out_targets || max_targets <= 0 ||
        a->item_count < 0 || a->item_count > MAX_ATTENTION_ITEMS) return 0;

    int selected[MAX_ATTENTION_ITEMS];
    float scores[MAX_ATTENTION_ITEMS];
    int count = 0;
    for (int i = 0; i < a->item_count; ++i) {
        attention_compute_salience(a, i);
        float score = a->items[i].salience;
        if (score < SPOTLIGHT_THRESHOLD) continue;
        int position = count;
        while (position > 0 && scores[position - 1] < score) {
            selected[position] = selected[position - 1];
            scores[position] = scores[position - 1];
            --position;
        }
        selected[position] = i;
        scores[position] = score;
        ++count;
    }

    if (count > max_targets) count = max_targets;
    for (int i = 0; i < count; ++i) out_targets[i] = a->items[selected[i]].target;
    return count;
}

void attention_top_down(AttentionState* a, const char* goal, float strength) {
    if (!a || !goal || !isfinite(strength)) return;
    for (int i = 0; i < a->item_count; i++) {
        if (strstr(a->items[i].target, goal) || strcmp(a->items[i].target, goal) == 0) {
            a->items[i].relevance = fminf(1.0f, fmaxf(0.0f, a->items[i].relevance + strength));
            a->items[i].mode = ATTN_TOP_DOWN;
            attention_compute_salience(a, i);
        }
    }
}

static int attention_track_stimulus(AttentionState* a, const char* stimulus) {
    for (int i = 0; i < a->item_count; ++i) {
        if (strcmp(a->items[i].target, stimulus) == 0) return i;
    }
    if (a->item_count >= MAX_ATTENTION_ITEMS ||
        strlen(stimulus) >= sizeof(a->items[0].target)) return -1;
    int index = a->item_count++;
    AttentionItem* item = &a->items[index];
    memset(item, 0, sizeof(*item));
    safe_strcpy(item->target, stimulus, sizeof(item->target));
    item->priority = 0.3f;
    item->relevance = 0.3f;
    item->novelty = 0.5f;
    item->urgency = 0.0f;
    item->mode = ATTN_BOTTOM_UP;
    return index;
}

void attention_bottom_up(AttentionState* a, const char* stimulus, float novelty, float urgency) {
    if (!a || !stimulus || stimulus[0] == '\0' ||
        !isfinite(novelty) || !isfinite(urgency) ||
        a->item_count < 0 || a->item_count > MAX_ATTENTION_ITEMS) return;
    int idx = attention_track_stimulus(a, stimulus);
    if (idx < 0) return;

    /* New evidence updates the stimulus features; it does not seize focus
     * merely because it arrived last. The selector compares all candidates. */
    a->items[idx].novelty = fminf(1.0f, fmaxf(0.0f, novelty));
    a->items[idx].urgency = fminf(1.0f, fmaxf(0.0f, urgency));
    a->items[idx].mode = ATTN_BOTTOM_UP;
    attention_compute_salience(a, idx);
    (void)attention_select_next(a);
}

int attention_select_next(AttentionState* a) {
    if (!a || a->item_count <= 0 || a->item_count > MAX_ATTENTION_ITEMS) return -1;
    int best = -1;
    float best_score = -1.0f;
    time_t now = time(NULL);
    for (int i = 0; i < a->item_count; i++) {
        attention_compute_salience(a, i);
        float score = a->items[i].salience;
        if (i != a->current_focus && a->items[i].focus_count > 0) {
            time_t age = now >= a->items[i].last_focused
                ? now - a->items[i].last_focused : 0;
            score -= a->inhibition_factor / (1.0f + (float)age);
        }
        if (score > best_score) {
            best_score = score;
            best = i;
        }
    }
    if (best >= 0 && best != a->current_focus &&
        best_score >= SPOTLIGHT_THRESHOLD) {
        a->current_focus = best;
        a->current_attention_span = 1.0f;
        a->last_shift = now;
        a->total_shifts++;
    }
    return a->current_focus;
}

AttentionState* attention_module_state(void) {
    return &attention_state;
}

Module* attention_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "attention", &attention_state, attention_init, attention_run, attention_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: NUL-terminated within
 * the field, zero-padded past the NUL; nonempty unless allowed. */
static int attention_text_field(const char* field, size_t size,
                         int allow_empty) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || (nul == field && !allow_empty)) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

static int attention_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(AttentionCmdMsg)) return -1;
    AttentionCmdMsg p;
    memcpy(&p, msg->data, sizeof(p));
    if (p.magic != ATTENTION_CMD_MAGIC ||
        !isfinite(p.value) || p.value < 0.0f || p.value > 1.0f ||
        !isfinite(p.urgency) || p.urgency < 0.0f || p.urgency > 1.0f) {
        return -1;
    }
    AttentionState* a = &attention_state;
    if (a->item_count < 0 || a->item_count > MAX_ATTENTION_ITEMS) return -1;
    switch (p.op) {
    case ATTENTION_CMD_SHIFT: {
        if (p.urgency != 0.0f ||
            !attention_text_field(p.target, sizeof(p.target), 0)) return -1;
        for (int i = 0; i < a->item_count; i++) {
            if (strcmp(a->items[i].target, p.target) == 0)
                return attention_shift(a, p.target);
        }
        return -1; /* shift never creates a target */
    }
    case ATTENTION_CMD_TOP_DOWN: {
        if (p.urgency != 0.0f ||
            !attention_text_field(p.target, sizeof(p.target), 0)) return -1;
        int tracked = 0;
        for (int i = 0; i < a->item_count; i++) {
            if (strstr(a->items[i].target, p.target)) tracked = 1;
        }
        if (!tracked) return -1;
        attention_top_down(a, p.target, p.value);
        return 0;
    }
    case ATTENTION_CMD_BOTTOM_UP: {
        if (!attention_text_field(p.target, sizeof(p.target), 0)) return -1;
        int before = a->item_count;
        int known = 0;
        for (int i = 0; i < a->item_count; i++) {
            if (strcmp(a->items[i].target, p.target) == 0) known = 1;
        }
        if (!known && before >= MAX_ATTENTION_ITEMS) return -1;
        attention_bottom_up(a, p.target, p.value, p.urgency);
        return (known || a->item_count == before + 1) ? 0 : -1;
    }
    case ATTENTION_CMD_DEGRADE:
        if (p.urgency != 0.0f ||
            !attention_text_field(p.target, sizeof(p.target), 1) ||
            p.target[0] != '\0') return -1;
        attention_degrade(a, p.value);
        return 0;
    case ATTENTION_CMD_SELECT_NEXT:
        if (p.value != 0.0f || p.urgency != 0.0f ||
            !attention_text_field(p.target, sizeof(p.target), 1) ||
            p.target[0] != '\0' || a->item_count == 0) return -1;
        return attention_select_next(a) >= 0 ? 0 : -1;
    default:
        return -1;
    }
}

int attention_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return attention_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AttentionFocusMsg)) {
        return -1;
    }
    AttentionFocusMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!attention_text_field(payload.target, sizeof(payload.target), 0) ||
        !isfinite(payload.priority) || payload.priority < 0.0f ||
        payload.priority > 1.0f) {
        return -1;
    }
    return attention_focus(&attention_state, payload.target,
                           payload.priority) >= 0 ? 0 : -1;
}
