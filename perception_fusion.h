#ifndef PERCEPTION_FUSION_H
#define PERCEPTION_FUSION_H

/*
 * perception_fusion.h — bounded multi-source perception fusion.
 *
 * Registered module (full underscore name). Channels are named
 * measurement sources with a reliability weight; samples are
 * accepted only when finite, confidence in [0,1], and not older
 * than the channel's last sample. Fusion is a reliability-and-
 * confidence weighted mean over fresh channels, with the weighted
 * spread reported as disagreement. Fusion ABSTAINS (counted, no
 * value fabricated) when too few fresh sources, total weight too
 * low, or disagreement exceeds the configured bound. Rejected
 * samples are counted by reason and never move state.
 * No device is claimed: producers supply samples explicitly.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define PERCEPTION_FUSION_MAX_CHANNELS 16
#define PERCEPTION_FUSION_NAME_MAX 32

typedef struct {
    char name[PERCEPTION_FUSION_NAME_MAX];
    float reliability;      /* (0,1] */
    int64_t stale_ms;       /* >0: freshness window */
    float last_value;
    float last_confidence;
    int64_t last_timestamp_ms;
    int has_sample;
    uint64_t accepted;
    uint64_t rejected;
} PerceptionFusionChannel;

typedef struct {
    PerceptionFusionChannel channels[PERCEPTION_FUSION_MAX_CHANNELS];
    int channel_count;
    int min_sources;        /* >=1, default 2 */
    float min_total_weight; /* >0, default 0.5 */
    float max_disagreement; /* >=0 weighted stddev bound, default 1.0 */
    uint64_t fused;
    uint64_t abstained;
    uint64_t rejected_nonfinite;
    uint64_t rejected_range;
    uint64_t rejected_unknown;
    uint64_t rejected_stale_order;
} PerceptionFusionState;

typedef struct {
    float value;
    float confidence;     /* weighted mean confidence, [0,1] */
    float disagreement;   /* weighted standard deviation */
    int sources_used;
    int sources_stale;
} PerceptionFusionResult;

void perception_fusion_init(void* state);
void perception_fusion_run(void* state);
void perception_fusion_cleanup(void* state);

/* Register/replace a channel. 0 ok, -1 invalid/full (state untouched). */
int perception_fusion_add_channel(PerceptionFusionState* s, const char* name,
                                  float reliability, int64_t stale_ms);
int perception_fusion_configure(PerceptionFusionState* s, int min_sources,
                                float min_total_weight, float max_disagreement);
/* 0 accepted, -1 rejected (counted). */
int perception_fusion_sample(PerceptionFusionState* s, const char* name,
                             float value, float confidence, int64_t timestamp_ms);
/* 0 fused (*out written), 1 abstained (counted, *out untouched), -1 invalid. */
int perception_fusion_fuse(PerceptionFusionState* s, int64_t now_ms,
                           PerceptionFusionResult* out);

/* Binary MSG_NOTIFY payload: one sample. Name NUL-terminated, zero-padded. */
typedef struct {
    uint32_t magic; /* PERCEPTION_FUSION_SAMPLE_MAGIC */
    char name[PERCEPTION_FUSION_NAME_MAX];
    float value;
    float confidence;
    int64_t timestamp_ms;
} PerceptionFusionSampleMsg;
#define PERCEPTION_FUSION_SAMPLE_MAGIC UINT32_C(0x50465553) /* "PFUS" */

/* MSG_NOTIFY exact PerceptionFusionSampleMsg records a sample;
 * anything else, remote origin, or a rejected sample returns -1. */
int perception_fusion_handle_message(const Message* msg);

PerceptionFusionState* perception_fusion_module_state(void);
Module* perception_fusion_module(void);

#endif
