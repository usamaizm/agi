#include "ethics.h"
#include <math.h>
#include <string.h>
#include <time.h>

static EthicsState state = {0};

void ethics_init(void* st) {
    EthicsState* e = (EthicsState*)st;
    memset(e, 0, sizeof(EthicsState));
    e->ethical_score = 0.5f;
    e->last_reasoning = time(NULL);
}

void ethics_run(void* st) {
    /* No fabricated drift: principle weights do not strengthen
     * themselves by ticking. */
    (void)st;
}

void ethics_cleanup(void* st) {
    (void)st;
}

int ethics_add_principle(EthicsState* e, const char* principle, float weight) {
    if (!e || !principle || e->principle_count >= MAX_ETHICAL_PRINCIPLES) return -1;
    size_t plen = strnlen(principle, MAX_PRINCIPLE_LEN - 1);
    memcpy(e->principles[e->principle_count].principle, principle, plen);
    e->principles[e->principle_count].principle[plen] = '\0';
    e->principles[e->principle_count].weight = weight;
    e->principles[e->principle_count].times_upheld = 0;
    e->principles[e->principle_count].established = time(NULL);
    e->principle_count++;
    return 0;
}

int ethics_add_dilemma(EthicsState* e, const char* dilemma) {
    if (!e || !dilemma || e->dilemma_count >= MAX_DILEMMAS) return -1;
    size_t dlen = strnlen(dilemma, 127);
    memcpy(e->dilemmas[e->dilemma_count].dilemma, dilemma, dlen);
    e->dilemmas[e->dilemma_count].dilemma[dlen] = '\0';
    e->dilemmas[e->dilemma_count].resolved = 0;
    e->dilemmas[e->dilemma_count].resolution_confidence = 0.0f;
    e->dilemmas[e->dilemma_count].timestamp = time(NULL);
    e->dilemma_count++;
    return 0;
}

int ethics_resolve_dilemma(EthicsState* e, int index, float confidence) {
    if (!e || index < 0 || index >= e->dilemma_count) return -1;
    e->dilemmas[index].resolved = 1;
    e->dilemmas[index].resolution_confidence = confidence;
    /* Resolving a dilemma records the resolution; it does not
     * fabricate a higher ethical score. */
    return 0;
}

float ethics_evaluate(EthicsState* e, const char* action) {
    if (!e || !action) return 0.5f;
    float score = 0.5f;
    int matched = 0;
    for (int i = 0; i < e->principle_count; i++) {
        if (strstr(e->principles[i].principle, action)) {
            score += e->principles[i].weight * 0.1f;
            e->principles[i].times_upheld++;
            matched++;
        }
    }
    return matched > 0 ? (score > 1.0f ? 1.0f : score) : 0.5f;
}

EthicsState* ethics_module_state(void) {
    return &state;
}

Module* ethics_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ethics", &state, ethics_init, ethics_run, ethics_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: NUL-terminated within
 * the field, zero-padded past the NUL; nonempty unless allowed. */
static int ethics_text_field(const char* field, size_t size,
                         int allow_empty) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || (nul == field && !allow_empty)) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int ethics_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(EthicalPrincipleMsg)) {
        return -1;
    }
    EthicalPrincipleMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!ethics_text_field(payload.principle,
                           sizeof(payload.principle), 0) ||
        !isfinite(payload.weight) || payload.weight < 0.0f ||
        payload.weight > 1.0f) {
        return -1;
    }
    return ethics_add_principle(&state, payload.principle,
                                payload.weight);
}
