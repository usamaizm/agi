#include "gut.h"
#include "knowledge.h"
#include "ai.h"
#include "emotion.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static GutState gut_state = {0};

void gut_init(void* state) {
    GutState* g = (GutState*)state;
    g->feeling_count = 0;
    g->overall_state = 0.5f;
    g->last_gut_check = time(NULL);

}

int gut_feel(GutState* g, const char* feeling, float intensity) {
    if (!g || !feeling || g->feeling_count >= MAX_GUT_FEELINGS) return -1;

    size_t len = strnlen(feeling, 47);
    memcpy(g->feelings[g->feeling_count].feeling, feeling, len);
    g->feelings[g->feeling_count].feeling[len] = '\0';
    g->feelings[g->feeling_count].intensity = intensity;
    g->feelings[g->feeling_count].urgency = intensity < 0.0f ? 0.0f : (intensity > 1.0f ? 1.0f : intensity);
    g->feelings[g->feeling_count].timestamp = time(NULL);

    g->feeling_count++;
    return g->feeling_count - 1;
}

int gut_respond(GutState* g) {
    if (!g || g->feeling_count == 0) return 0;

    int response = 0;
    for (int i = 0; i < g->feeling_count; i++) {
        if (g->feelings[i].urgency > 0.7f) {
            response = 1;
            break;
        }
    }


    float total_intensity = 0.0f;
    for (int i = 0; i < g->feeling_count; i++) {
        total_intensity += g->feelings[i].intensity;
    }
    g->overall_state = total_intensity / (float)g->feeling_count;

    return response;
}

float gut_get_state(GutState* g) {
    return g ? g->overall_state : 0.5f;
}

void gut_run(void* state) {
    (void)state;
}

void gut_cleanup(void* state) {
    GutState* g = (GutState*)state;
    if (g) {
        printf("[Gut] Feelings: %d, State: %.2f\n", g->feeling_count, g->overall_state);
    }
}

GutState* gut_module_state(void) {
    return &gut_state;
}

Module* gut_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "gut", &gut_state, gut_init, gut_run, gut_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: nonempty,
 * NUL-terminated within the field, zero-padded past the NUL. */
static int gut_text_field(const char* field, size_t size) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || nul == field) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int gut_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(GutFeelingMsg)) {
        return -1;
    }
    GutFeelingMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!gut_text_field(payload.feeling, sizeof(payload.feeling)) ||
        !isfinite(payload.intensity) || payload.intensity < 0.0f ||
        payload.intensity > 1.0f) {
        return -1;
    }
    return gut_feel(&gut_state, payload.feeling, payload.intensity) < 0
               ? -1 : 0;
}
