#include "hypothesis_engine.h"
#include <math.h>
#include <string.h>

static bool engine_valid(const HypothesisEngine *e) {
    if (!e || e->count > HYPOTHESIS_MAX) return false;
    for (size_t i = 0; i < e->count; ++i) {
        const Hypothesis *h = &e->items[i];
        if (h->id == 0 || !memchr(h->statement, '\\0', sizeof(h->statement)) ||
            h->statement[0] == '\\0' || h->evidence_count > HYPOTHESIS_EVIDENCE_MAX ||
            h->status < HYPOTHESIS_OPEN || h->status > HYPOTHESIS_MIXED ||
            !isfinite(h->support_weight) || h->support_weight < 0.0 ||
            !isfinite(h->refute_weight) || h->refute_weight < 0.0)
            return false;
        for (size_t j = 0; j < h->evidence_count; ++j) {
            const HypothesisEvidence *x = &h->evidence[j];
            if (!memchr(x->source, '\\0', sizeof(x->source)) || x->source[0] == '\\0' ||
                (x->polarity != EVIDENCE_SUPPORTS && x->polarity != EVIDENCE_REFUTES) ||
                !isfinite(x->weight) || x->weight <= 0.0 || x->weight > 1.0)
                return false;
            for (size_t k = 0; k < j; ++k)
                if (strcmp(h->evidence[k].source, x->source) == 0) return false;
        }
    }
    return true;
}

void hypothesis_engine_init(HypothesisEngine *e) {
    if (e) memset(e, 0, sizeof(*e));
}

uint32_t hypothesis_add(HypothesisEngine *e, const char *s) {
    if (!e) return 0;
    if (!engine_valid(e) || !s || !s[0] || strnlen(s, HYPOTHESIS_TEXT) >= HYPOTHESIS_TEXT ||
        e->count >= HYPOTHESIS_MAX) {
        if (e->rejected != UINT64_MAX) e->rejected++;
        return 0;
    }
    Hypothesis *h = &e->items[e->count];
    memset(h, 0, sizeof(*h));
    h->id = (uint32_t)e->count + 1;
    memcpy(h->statement, s, strlen(s) + 1);
    h->status = HYPOTHESIS_OPEN;
    e->count++;
    return h->id;
}

const Hypothesis *hypothesis_get(const HypothesisEngine *e, uint32_t id) {
    if (!id || !engine_valid(e)) return NULL;
    for (size_t i = 0; i < e->count; ++i)
        if (e->items[i].id == id) return &e->items[i];
    return NULL;
}

bool hypothesis_add_evidence(HypothesisEngine *e, uint32_t id,
                             EvidencePolarity p, double w, const char *src) {
    if (!e) return false;
    if (!engine_valid(e) || !id || !src || !src[0] ||
        strnlen(src, HYPOTHESIS_TEXT) >= HYPOTHESIS_TEXT ||
        !isfinite(w) || w <= 0.0 || w > 1.0 ||
        (p != EVIDENCE_SUPPORTS && p != EVIDENCE_REFUTES)) {
        if (e->rejected != UINT64_MAX) e->rejected++;
        return false;
    }
    for (size_t i = 0; i < e->count; ++i) {
        Hypothesis *h = &e->items[i];
        if (h->id != id) continue;
        if (h->evidence_count >= HYPOTHESIS_EVIDENCE_MAX) {
            if (e->rejected != UINT64_MAX) e->rejected++;
            return false;
        }
        for (size_t j = 0; j < h->evidence_count; ++j) {
            if (strcmp(h->evidence[j].source, src) == 0) {
                if (e->rejected != UINT64_MAX) e->rejected++;
                return false;
            }
        }
        double next = p == EVIDENCE_SUPPORTS ? h->support_weight + w : h->refute_weight + w;
        if (!isfinite(next)) {
            if (e->rejected != UINT64_MAX) e->rejected++;
            return false;
        }
        HypothesisEvidence *x = &h->evidence[h->evidence_count];
        memset(x, 0, sizeof(*x));
        memcpy(x->source, src, strlen(src) + 1);
        x->polarity = p;
        x->weight = w;
        h->evidence_count++;
        if (p == EVIDENCE_SUPPORTS) h->support_weight = next;
        else h->refute_weight = next;
        if (h->support_weight > 0.0 && h->refute_weight > 0.0) h->status = HYPOTHESIS_MIXED;
        else if (h->support_weight > h->refute_weight) h->status = HYPOTHESIS_SUPPORTED;
        else if (h->refute_weight > h->support_weight) h->status = HYPOTHESIS_REFUTED;
        else h->status = HYPOTHESIS_OPEN;
        return true;
    }
    if (e->rejected != UINT64_MAX) e->rejected++;
    return false;
}
