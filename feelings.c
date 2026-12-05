#include "feelings.h"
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
            if (cause) { strncpy(f->feelings[i].cause, cause, 63); f->feelings[i].cause[63] = '\0'; }
            f->feelings[i].timestamp = time(NULL);
            return;
        }
    }
    
    if (f->feeling_count < MAX_FEELINGS) {
        strncpy(f->feelings[f->feeling_count].name, feeling, 31);
        f->feelings[f->feeling_count].name[31] = '\0';
        f->feelings[f->feeling_count].intensity = intensity;
        if (cause) { strncpy(f->feelings[f->feeling_count].cause, cause, 63); f->feelings[f->feeling_count].cause[63] = '\0'; }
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