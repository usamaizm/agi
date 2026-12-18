#include "feelings.h"
#include <math.h>
#include <string.h>
#include <time.h>

void feelings_init(void* state) {
    FeelingsState* f = (FeelingsState*)state;
    f->feeling_count = 0;
    f->warmth = 0.5f;
    f->comfort = 0.5f;
    f->tension = 0.2f;
    f->last_feeling_time = time(NULL);
    
    feelings_sense(f, "curious", 0.6f, "new_input");
    feelings_sense(f, "interested", 0.5f, "learning");
    feelings_sense(f, "alive", 0.7f, "existing");
}

void feelings_run(void* state) {
    FeelingsState* f = (FeelingsState*)state;
    
    feelings_decay(f);
    
    f->warmth *= 0.999f;
    f->comfort *= 0.998f;
    f->tension *= 0.997f;
}

void feelings_cleanup(void* state) {
    (void)state;
}

void feelings_sense(FeelingsState* f, const char* feeling, float intensity, const char* cause) {
    if (!f || !feeling) return;
    
    for (int i = 0; i < f->feeling_count; i++) {
        if (strcmp(f->feelings[i].name, feeling) == 0) {
            f->feelings[i].intensity = intensity;
            if (cause) { size_t clen = strnlen(cause, 63); memcpy(f->feelings[i].cause, cause, clen); f->feelings[i].cause[clen] = '\0'; }
            f->feelings[i].timestamp = time(NULL);
            return;
        }
    }
    
    if (f->feeling_count < MAX_FEELINGS) {
        size_t nlen = strnlen(feeling, 31);
        memcpy(f->feelings[f->feeling_count].name, feeling, nlen);
        f->feelings[f->feeling_count].name[nlen] = '\0';
        f->feelings[f->feeling_count].intensity = intensity;
        if (cause) { size_t clen = strnlen(cause, 63); memcpy(f->feelings[f->feeling_count].cause, cause, clen); f->feelings[f->feeling_count].cause[clen] = '\0'; }
        f->feelings[f->feeling_count].timestamp = time(NULL);
        f->feeling_count++;
        f->last_feeling_time = time(NULL);
    }
}

const char* feelings_current(FeelingsState* f) {
    if (!f || f->feeling_count == 0) return NULL;
    
    float max_int = 0.0f;
    int best = 0;
    for (int i = 0; i < f->feeling_count; i++) {
        if (f->feelings[i].intensity > max_int) {
            max_int = f->feelings[i].intensity;
            best = i;
        }
    }
    return f->feelings[best].name;
}

void feelings_decay(FeelingsState* f) {
    if (!f) return;
    for (int i = 0; i < f->feeling_count; i++) {
        f->feelings[i].intensity *= 0.995f;
    }
}

static FeelingsState state = {0};

FeelingsState* feelings_module_state(void) {
    return &state;
}

Module* feelings_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "feelings", &state, feelings_init, feelings_run, feelings_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: NUL-terminated within
 * the field, zero-padded past the NUL; nonempty unless allowed. */
static int feelings_text_field(const char* field, size_t size,
                               int allow_empty) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || (nul == field && !allow_empty)) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int feelings_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FeelingsSenseMsg)) {
        return -1;
    }
    FeelingsSenseMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!feelings_text_field(payload.name, sizeof(payload.name), 0) ||
        !feelings_text_field(payload.cause, sizeof(payload.cause), 1) ||
        !isfinite(payload.intensity) || payload.intensity < 0.0f ||
        payload.intensity > 1.0f) {
        return -1;
    }
    /* feelings_sense updates an existing name in place but silently
     * drops a new name when full; reject that case explicitly. */
    int known = 0;
    for (int i = 0; i < state.feeling_count; i++) {
        if (strcmp(state.feelings[i].name, payload.name) == 0) {
            known = 1;
            break;
        }
    }
    if (!known && state.feeling_count >= MAX_FEELINGS) return -1;
    feelings_sense(&state, payload.name, payload.intensity,
                   payload.cause);
    return 0;
}
