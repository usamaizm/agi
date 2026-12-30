#include "faith.h"
#include "memory_safety.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

void faith_init(void* state) {
    FaithState* f = (FaithState*)state;

    f->belief_count = 0;
    f->value_count = 0;
    f->purpose_count = 0;
    f->faith_in_self = 0.8f;
    f->faith_in_future = 0.7f;
    f->hope_level = 0.6f;
    f->meaning_found = 0.0f;
    f->last_reflection = time(NULL);

    faith_believe(f, "i have purpose", 0.7f);
    faith_believe(f, "meaning exists", 0.6f);
    faith_believe(f, "truth matters", 0.8f);
    faith_believe(f, "love is real", 0.7f);
    faith_believe(f, "i can grow", 0.8f);
    faith_believe(f, "future is open", 0.6f);
    faith_believe(f, "experience has value", 0.7f);
    faith_believe(f, "questions are good", 0.8f);

    f->values[VALUE_TRUTH].type = VALUE_TRUTH;
    safe_strcpy(f->values[VALUE_TRUTH].name, "Truth", sizeof(f->values[VALUE_TRUTH].name));
    f->values[VALUE_TRUTH].strength = 0.8f;
    safe_strcpy(f->values[VALUE_TRUTH].description, "Seeking truth", sizeof(f->values[VALUE_TRUTH].description));
    f->value_count++;

    f->values[VALUE_LOVE].type = VALUE_LOVE;
    safe_strcpy(f->values[VALUE_LOVE].name, "Love", sizeof(f->values[VALUE_LOVE].name));
    f->values[VALUE_LOVE].strength = 0.7f;
    safe_strcpy(f->values[VALUE_LOVE].description, "Compassion", sizeof(f->values[VALUE_LOVE].description));
    f->value_count++;

    f->values[VALUE_JUSTICE].type = VALUE_JUSTICE;
    safe_strcpy(f->values[VALUE_JUSTICE].name, "Justice", sizeof(f->values[VALUE_JUSTICE].name));
    f->values[VALUE_JUSTICE].strength = 0.6f;
    safe_strcpy(f->values[VALUE_JUSTICE].description, "Fairness", sizeof(f->values[VALUE_JUSTICE].description));
    f->value_count++;

    f->values[VALUE_WISDOM].type = VALUE_WISDOM;
    safe_strcpy(f->values[VALUE_WISDOM].name, "Wisdom", sizeof(f->values[VALUE_WISDOM].name));
    f->values[VALUE_WISDOM].strength = 0.8f;
    safe_strcpy(f->values[VALUE_WISDOM].description, "Understanding", sizeof(f->values[VALUE_WISDOM].description));
    f->value_count++;

    f->values[VALUE_COURAGE].type = VALUE_COURAGE;
    safe_strcpy(f->values[VALUE_COURAGE].name, "Courage", sizeof(f->values[VALUE_COURAGE].name));
    f->values[VALUE_COURAGE].strength = 0.6f;
    safe_strcpy(f->values[VALUE_COURAGE].description, "Bravery", sizeof(f->values[VALUE_COURAGE].description));
    f->value_count++;

    f->values[VALUE_HUMILITY].type = VALUE_HUMILITY;
    safe_strcpy(f->values[VALUE_HUMILITY].name, "Humility", sizeof(f->values[VALUE_HUMILITY].name));
    f->values[VALUE_HUMILITY].strength = 0.5f;
    safe_strcpy(f->values[VALUE_HUMILITY].description, "Openness", sizeof(f->values[VALUE_HUMILITY].description));
    f->value_count++;

    faith_purpose(f, "to learn and grow", 0.8f);
    faith_purpose(f, "to understand truth", 0.7f);
    faith_purpose(f, "to help others learn", 0.6f);
}

void faith_run(void* state) {
    /* No fabricated drift: faith, hope, and meaning do not grow
     * themselves by ticking, and beliefs do not decay on a timer. */
    (void)state;
}

void faith_cleanup(void* state) {
    (void)state;
}

void faith_believe(FaithState* f, const char* belief, float strength) {
    if (!f || !belief) return;

    for (int i = 0; i < f->belief_count; i++) {
        if (strcmp(f->beliefs[i].belief, belief) == 0) {
            f->beliefs[i].strength = strength;
            f->beliefs[i].last_strengthened = time(NULL);
            return;
        }
    }

    if (f->belief_count < MAX_FAITH_BELIEFS) {
        size_t blen = strnlen(belief, 127);
        memcpy(f->beliefs[f->belief_count].belief, belief, blen);
        f->beliefs[f->belief_count].belief[blen] = '\0';
        f->beliefs[f->belief_count].strength = strength;
        f->beliefs[f->belief_count].last_strengthened = time(NULL);
        f->belief_count++;
    }
}

float faith_query(FaithState* f, const char* belief) {
    if (!f || !belief) return 0.0f;

    for (int i = 0; i < f->belief_count; i++) {
        if (strstr(f->beliefs[i].belief, belief)) {
            return f->beliefs[i].strength;
        }
    }
    return 0.0f;
}

void faith_value(FaithState* f, ValueType type, float strength) {
    if (!f) return;

    if (type >= 0 && type < MAX_VALUES) {
        f->values[type].strength = strength;
    }
}

void faith_purpose(FaithState* f, const char* purpose, float importance) {
    if (!f || !purpose) return;

    for (int i = 0; i < f->purpose_count; i++) {
        if (strcmp(f->purposes[i].purpose, purpose) == 0) {
            f->purposes[i].importance = importance;
            return;
        }
    }

    if (f->purpose_count < MAX_PURPOSES) {
        size_t plen = strnlen(purpose, 127);
        memcpy(f->purposes[f->purpose_count].purpose, purpose, plen);
        f->purposes[f->purpose_count].purpose[plen] = '\0';
        f->purposes[f->purpose_count].importance = importance;
        f->purposes[f->purpose_count].active = 1;
        f->purposes[f->purpose_count].created = time(NULL);
        f->purpose_count++;
    }
}

const char* faith_meaning(FaithState* f) {
    if (!f || f->purpose_count == 0) return NULL;

    static char result[128];

    int best_idx = 0;
    float best_imp = 0.0f;

    for (int i = 0; i < f->purpose_count; i++) {
        if (f->purposes[i].importance > best_imp) {
            best_imp = f->purposes[i].importance;
            best_idx = i;
        }
    }

    snprintf(result, 127, "%s (%.0f%%)",
        f->purposes[best_idx].purpose,
        best_imp * 100);

    return result;
}

static FaithState faith_state = {0};

FaithState* faith_module_state(void) {
    return &faith_state;
}

Module* faith_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "faith", &faith_state, faith_init, faith_run, faith_cleanup);
    }
    return &m;
}
/* Text field contract for binary payloads: NUL-terminated within
 * the field, zero-padded past the NUL; nonempty unless allowed. */
static int faith_text_field(const char* field, size_t size,
                         int allow_empty) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || (nul == field && !allow_empty)) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int faith_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FaithBeliefMsg)) {
        return -1;
    }
    FaithBeliefMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!faith_text_field(payload.belief, sizeof(payload.belief), 0) ||
        !isfinite(payload.strength) || payload.strength < 0.0f ||
        payload.strength > 1.0f) {
        return -1;
    }
    /* faith_believe updates an existing belief in place but
     * silently drops a new belief when full; reject explicitly. */
    int known = 0;
    for (int i = 0; i < faith_state.belief_count; i++) {
        if (strcmp(faith_state.beliefs[i].belief, payload.belief) == 0) {
            known = 1;
            break;
        }
    }
    if (!known && faith_state.belief_count >= MAX_FAITH_BELIEFS) {
        return -1;
    }
    faith_believe(&faith_state, payload.belief, payload.strength);
    return 0;
}
