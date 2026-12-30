#include "intuition.h"
#include "knowledge.h"
#include "reasoning.h"
#include "brain.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static IntuitionState intuition_state = {0};

void intuition_init(void* state) {
    IntuitionState* i = (IntuitionState*)state;
    i->intuition_count = 0;
    i->trust_level = 0.5f;
    i->last_insight_time = time(NULL);
}

int intuition_receive(IntuitionState* i, const char* description, float confidence) {
    if (!i || !description || i->intuition_count >= MAX_INTUITION_ITEMS) return -1;

    size_t len = strnlen(description, 95);
    memcpy(i->intuitions[i->intuition_count].description, description, len);
    i->intuitions[i->intuition_count].description[len] = '\0';
    i->intuitions[i->intuition_count].confidence = confidence;
    i->intuitions[i->intuition_count].alignment = 0.5f;
    i->intuitions[i->intuition_count].timestamp = time(NULL);
    i->intuitions[i->intuition_count].source = -1;

    i->intuition_count++;
    return i->intuition_count - 1;
}

int intuition_evaluate(IntuitionState* i) {
    if (!i || i->intuition_count == 0) return 0;

    int high_confidence = 0;
    float total_alignment = 0.0f;

    for (int j = 0; j < i->intuition_count; j++) {
        if (i->intuitions[j].confidence > 0.7f) {
            high_confidence++;
        }
        total_alignment += i->intuitions[j].alignment;
    }


    i->trust_level = 0.8f * i->trust_level + 0.2f * ((float)high_confidence / (float)i->intuition_count);

    return high_confidence;
}

float intuition_get_trust(IntuitionState* i) {
    return i ? i->trust_level : 0.0f;
}

void intuition_run(void* state) {
    (void)state;
}

void intuition_cleanup(void* state) {
    IntuitionState* i = (IntuitionState*)state;
    if (i) {
        printf("[Intuition] Count: %d, Trust: %.2f\n", i->intuition_count, i->trust_level);
    }
}

IntuitionState* intuition_module_state(void) {
    return &intuition_state;
}

Module* intuition_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "intuition", &intuition_state, intuition_init, intuition_run, intuition_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: nonempty,
 * NUL-terminated within the field, zero-padded past the NUL. */
static int intuition_text_field(const char* field, size_t size) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || nul == field) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int intuition_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IntuitionMsg)) {
        return -1;
    }
    IntuitionMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!intuition_text_field(payload.description,
                              sizeof(payload.description)) ||
        !isfinite(payload.confidence) || payload.confidence < 0.0f ||
        payload.confidence > 1.0f) {
        return -1;
    }
    return intuition_receive(&intuition_state, payload.description,
                             payload.confidence) < 0 ? -1 : 0;
}
