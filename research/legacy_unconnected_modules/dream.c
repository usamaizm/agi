#include "dream.h"
#include <time.h>
#include <stdlib.h>

void dream_init(void* state) {
    DreamState* d = (DreamState*)state;
    d->vividness = 0.5f;
    d->coherence = 0.3f;
    d->emotional_valence = 0.0f;
    d->narrative_fragments = 0;
    d->is_dreaming = 0;
}

void dream_run(void* state) {
    DreamState* d = (DreamState*)state;

    if (!d->is_dreaming) {
        d->vividness *= 0.98f;
        return;
    }

    long elapsed = time(NULL) % 100;
    if (elapsed > 30) {
        d->coherence += 0.01f;
        if (d->coherence > 1.0f) d->coherence = 1.0f;
    }

    d->narrative_fragments += (rand() % 3);
    d->emotional_valence += ((float)(rand() % 200) - 100.0f) / 1000.0f;
    if (d->emotional_valence > 1.0f) d->emotional_valence = 1.0f;
    if (d->emotional_valence < -1.0f) d->emotional_valence = -1.0f;
}

void dream_cleanup(void* state) {
    (void)state;
}

void dream_begin(DreamState* d) {
    if (!d) return;
    d->is_dreaming = 1;
    d->vividness = 0.7f;
    d->coherence = 0.2f;
    d->emotional_valence = 0.0f;
    d->narrative_fragments = 0;
}

void dream_end(DreamState* d) {
    if (!d) return;
    d->is_dreaming = 0;
    d->vividness *= 0.3f;
    d->coherence = 0.0f;
}

float dream_get_vividness(DreamState* d) {
    return d ? d->vividness : 0.0f;
}

static DreamState state = {0};

DreamState* dream_module_state(void) {
    return &state;
}

Module* dream_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "dream", &state, dream_init, dream_run, dream_cleanup);
    }
    return &m;
}
