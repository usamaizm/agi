/*
 * perception_fusion.c — bounded multi-source perception fusion.
 * Weighted mean over fresh channels; abstains rather than
 * fabricating when sources are few, weak, stale, or disagreeing.
 */
#include "perception_fusion.h"

#include <math.h>
#include <string.h>

static PerceptionFusionState state;

static int valid_name(const char* name) {
    if (!name || !name[0]) return 0;
    return strlen(name) < PERCEPTION_FUSION_NAME_MAX;
}

void perception_fusion_init(void* st) {
    PerceptionFusionState* s = (PerceptionFusionState*)st;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->min_sources = 2;
    s->min_total_weight = 0.5f;
    s->max_disagreement = 1.0f;
}

void perception_fusion_run(void* st) { (void)st; }
void perception_fusion_cleanup(void* st) { (void)st; }

int perception_fusion_add_channel(PerceptionFusionState* s, const char* name,
                                  float reliability, int64_t stale_ms) {
    if (!s || !valid_name(name) || !isfinite(reliability) ||
        reliability <= 0.0f || reliability > 1.0f || stale_ms <= 0) {
        return -1;
    }
    for (int i = 0; i < s->channel_count; i++) {
        if (strcmp(s->channels[i].name, name) == 0) {
            s->channels[i].reliability = reliability;
            s->channels[i].stale_ms = stale_ms;
            s->channels[i].has_sample = 0;
            return 0;
        }
    }
    if (s->channel_count >= PERCEPTION_FUSION_MAX_CHANNELS) return -1;
    PerceptionFusionChannel* c = &s->channels[s->channel_count++];
    memset(c, 0, sizeof(*c));
    memcpy(c->name, name, strlen(name) + 1);
    c->reliability = reliability;
    c->stale_ms = stale_ms;
    return 0;
}

int perception_fusion_configure(PerceptionFusionState* s, int min_sources,
                                float min_total_weight, float max_disagreement) {
    if (!s || min_sources < 1 ||
        min_sources > PERCEPTION_FUSION_MAX_CHANNELS ||
        !isfinite(min_total_weight) || min_total_weight <= 0.0f ||
        !isfinite(max_disagreement) || max_disagreement < 0.0f) {
        return -1;
    }
    s->min_sources = min_sources;
    s->min_total_weight = min_total_weight;
    s->max_disagreement = max_disagreement;
    return 0;
}

int perception_fusion_sample(PerceptionFusionState* s, const char* name,
                             float value, float confidence, int64_t timestamp_ms) {
    if (!s || !valid_name(name)) return -1;
    PerceptionFusionChannel* c = NULL;
    for (int i = 0; i < s->channel_count; i++) {
        if (strcmp(s->channels[i].name, name) == 0) c = &s->channels[i];
    }
    if (!c) { s->rejected_unknown++; return -1; }
    if (!isfinite(value) || !isfinite(confidence)) {
        s->rejected_nonfinite++; c->rejected++; return -1;
    }
    if (confidence < 0.0f || confidence > 1.0f) {
        s->rejected_range++; c->rejected++; return -1;
    }
    if (c->has_sample && timestamp_ms < c->last_timestamp_ms) {
        s->rejected_stale_order++; c->rejected++; return -1;
    }
    c->last_value = value;
    c->last_confidence = confidence;
    c->last_timestamp_ms = timestamp_ms;
    c->has_sample = 1;
    c->accepted++;
    return 0;
}

int perception_fusion_fuse(PerceptionFusionState* s, int64_t now_ms,
                           PerceptionFusionResult* out) {
    if (!s || !out) return -1;
    double weight_sum = 0.0, value_sum = 0.0, conf_sum = 0.0;
    int used = 0, stale = 0;
    for (int i = 0; i < s->channel_count; i++) {
        PerceptionFusionChannel* c = &s->channels[i];
        if (!c->has_sample) continue;
        if (now_ms < c->last_timestamp_ms ||
            now_ms - c->last_timestamp_ms > c->stale_ms) {
            stale++;
            continue;
        }
        double w = (double)c->reliability * (double)c->last_confidence;
        if (w <= 0.0) continue;
        weight_sum += w;
        value_sum += w * (double)c->last_value;
        conf_sum += w * (double)c->last_confidence;
        used++;
    }
    if (used < s->min_sources || weight_sum < (double)s->min_total_weight) {
        s->abstained++;
        return 1;
    }
    double mean = value_sum / weight_sum;
    double var = 0.0;
    for (int i = 0; i < s->channel_count; i++) {
        PerceptionFusionChannel* c = &s->channels[i];
        if (!c->has_sample || now_ms < c->last_timestamp_ms ||
            now_ms - c->last_timestamp_ms > c->stale_ms) {
            continue;
        }
        double w = (double)c->reliability * (double)c->last_confidence;
        if (w <= 0.0) continue;
        double d = (double)c->last_value - mean;
        var += w * d * d;
    }
    double disagreement = sqrt(var / weight_sum);
    if (!isfinite(mean) || !isfinite(disagreement) ||
        disagreement > (double)s->max_disagreement) {
        s->abstained++;
        return 1;
    }
    out->value = (float)mean;
    out->confidence = (float)(conf_sum / weight_sum);
    out->disagreement = (float)disagreement;
    out->sources_used = used;
    out->sources_stale = stale;
    s->fused++;
    return 0;
}

int perception_fusion_handle_message(const Message* msg) {
    if (!msg || msg->is_remote || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PerceptionFusionSampleMsg)) {
        return -1;
    }
    PerceptionFusionSampleMsg m;
    memcpy(&m, msg->data, sizeof(m));
    if (m.magic != PERCEPTION_FUSION_SAMPLE_MAGIC) return -1;
    const char* nul = memchr(m.name, '\0', sizeof(m.name));
    if (!nul || nul == m.name) return -1;
    for (const char* p = nul + 1; p < m.name + sizeof(m.name); p++) {
        if (*p != '\0') return -1;
    }
    if (state.min_sources == 0) perception_fusion_init(&state);
    return perception_fusion_sample(&state, m.name, m.value, m.confidence,
                                    m.timestamp_ms);
}

PerceptionFusionState* perception_fusion_module_state(void) { return &state; }

Module* perception_fusion_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "perception_fusion", &state, perception_fusion_init,
                      perception_fusion_run, perception_fusion_cleanup);
    }
    return &m;
}
