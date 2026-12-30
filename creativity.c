#include "creativity.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>
#include <time.h>

static CreativityState creativity_state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int creativity_field(const char* field, size_t size,
                            int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int creativity_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

static int creativity_score(float value) {
    return value == -1.0f || creativity_unit(value);
}

static int creativity_counts_valid(const CreativityState* c) {
    return c->idea_count >= 0 && c->idea_count <= MAX_IDEAS &&
           c->association_count >= 0 &&
           c->association_count <= MAX_CREATIVE_ASSOCIATIONS;
}

void creativity_init(void* state_) {
    CreativityState* c = (CreativityState*)state_;
    if (!c) return;
    memset(c, 0, sizeof(*c));
}

void creativity_run(void* state_) {
    /* Ticking brainstorms nothing and rolls no dice. */
    (void)state_;
}

void creativity_cleanup(void* state_) {
    creativity_init(state_);
}

int creativity_add_idea(CreativityState* c, const char* idea) {
    if (!c || !idea || idea[0] == '\0' ||
        strlen(idea) >= sizeof(c->ideas[0].idea) ||
        !creativity_counts_valid(c) ||
        c->idea_count >= MAX_IDEAS) {
        return -1;
    }
    for (int i = 0; i < c->idea_count; i++) {
        if (strcmp(c->ideas[i].idea, idea) == 0) return -1;
    }
    Idea* entry = &c->ideas[c->idea_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->idea, idea, sizeof(entry->idea));
    entry->quality = -1.0f; /* unreported */
    entry->novelty = -1.0f; /* unreported */
    entry->developed = 0;
    entry->created_at = time(NULL);
    c->idea_count++;
    return 0;
}

int creativity_associate(CreativityState* c, const char* from,
                         const char* to, float strength) {
    if (!c || !from || !to || from[0] == '\0' || to[0] == '\0' ||
        strlen(from) >= sizeof(c->associations[0].from) ||
        strlen(to) >= sizeof(c->associations[0].to) ||
        !creativity_unit(strength) ||
        !creativity_counts_valid(c) ||
        c->association_count >= MAX_CREATIVE_ASSOCIATIONS) {
        return -1;
    }
    for (int i = 0; i < c->association_count; i++) {
        if (strcmp(c->associations[i].from, from) == 0 &&
            strcmp(c->associations[i].to, to) == 0) {
            return -1;
        }
    }
    Association* entry = &c->associations[c->association_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->from, from, sizeof(entry->from));
    safe_strcpy(entry->to, to, sizeof(entry->to));
    entry->strength = strength;
    c->association_count++;
    return 0;
}

void creativity_set_mode(CreativityState* c, CreativeMode mode) {
    if (!c || mode < CREATIVE_NONE ||
        mode > CREATIVE_TRANSFORMATIONAL) {
        return;
    }
    c->mode = mode;
}

char* creativity_develop(CreativityState* c, const char* idea) {
    if (!c || !idea || !creativity_counts_valid(c)) return NULL;
    for (int i = 0; i < c->idea_count; i++) {
        if (strcmp(c->ideas[i].idea, idea) == 0) {
            c->ideas[i].developed = 1;
            return c->ideas[i].idea;
        }
    }
    return NULL;
}

int creativity_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CreativityReportMsg)) {
        return -1;
    }
    CreativityReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!creativity_field(payload.idea, sizeof(payload.idea), 1) ||
        !creativity_score(payload.quality) ||
        !creativity_score(payload.novelty) ||
        (payload.developed != 0 && payload.developed != 1) ||
        payload.created_at < 0 ||
        payload.mode < CREATIVE_NONE ||
        payload.mode > CREATIVE_TRANSFORMATIONAL ||
        !creativity_unit(payload.creativity_level) ||
        (payload.brainstorming != 0 &&
         payload.brainstorming != 1) ||
        !creativity_counts_valid(&creativity_state)) {
        return -1;
    }
    if (payload.idea[0] == '\0') {
        if (payload.quality != 0.0f || payload.novelty != 0.0f ||
            payload.developed != 0 || payload.created_at != 0) {
            return -1;
        }
    } else {
        if (creativity_state.idea_count >= MAX_IDEAS) return -1;
        for (int i = 0; i < creativity_state.idea_count; i++) {
            if (strcmp(creativity_state.ideas[i].idea,
                       payload.idea) == 0) {
                return -1;
            }
        }
        Idea* entry =
            &creativity_state.ideas[creativity_state.idea_count];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->idea, payload.idea, sizeof(entry->idea));
        entry->quality = payload.quality;
        entry->novelty = payload.novelty;
        entry->developed = payload.developed;
        entry->created_at = (time_t)payload.created_at;
        creativity_state.idea_count++;
    }
    creativity_state.mode = (CreativeMode)payload.mode;
    creativity_state.creativity_level = payload.creativity_level;
    creativity_state.brainstorming = payload.brainstorming;
    return 0;
}

CreativityState* creativity_module_state(void) {
    return &creativity_state;
}

Module* creativity_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "creativity", &creativity_state,
                      creativity_init, creativity_run,
                      creativity_cleanup);
    }
    return &m;
}
