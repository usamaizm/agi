#ifndef MEMORY_CONSOLIDATION_H
#define MEMORY_CONSOLIDATION_H

/*
 * memory_consolidation — deterministic episodic -> semantic
 * consolidation (Lane AE).
 *
 * The legacy episodic consolidator only bumps significance in place
 * and forgetting deletes silently. This engine instead, in one
 * pure pass over caller-supplied episodes at a caller-supplied
 * tick (no wall clock, no randomness):
 *
 *   - clusters exact and near-duplicate episodes by normalized
 *     token-set similarity (Jaccard, milli-units);
 *   - emits a semantic candidate only when a cluster has enough
 *     supporting episodes from enough *distinct* sources at enough
 *     mean effective significance — repetition from one source is
 *     not corroboration;
 *   - candidates are PROPOSED only. Consolidation never accepts
 *     knowledge; promotion stays with the system's own later
 *     judgment under the owner's free-being direction;
 *   - forgetting produces retained tombstones with a reason,
 *     never silent deletion, and members of a consolidated
 *     candidate are protected from forgetting in the same pass;
 *   - accounting is exact: every input episode is a candidate
 *     member, a tombstone, or retained.
 *
 * Significance is integer milli-units (0..1000) throughout, so
 * decay, recall boost, similarity, and confidence are exact and
 * reproducible. Infrastructure beside node_bus / knowledge_base:
 * not a registered stock module, no production caller yet.
 */

#include <stdint.h>

#define MC_MAX_EPISODES 256
#define MC_MAX_CLUSTERS 128
#define MC_MAX_MEMBERS 32
#define MC_TEXT_MAX 128
#define MC_SOURCE_MAX 32

typedef enum {
    MC_OK = 0,
    MC_ERR_INVALID = -1,
    MC_ERR_CAPACITY = -2
} McStatus;

typedef struct {
    uint32_t id;                    /* nonzero, unique */
    char source[MC_SOURCE_MAX];     /* non-empty, NUL-terminated */
    char text[MC_TEXT_MAX];         /* non-empty, NUL-terminated */
    int significance_milli;         /* 0..1000 */
    int recall_count;               /* >= 0 */
    int64_t timestamp;              /* tick, <= now */
} McEpisode;

/* Fixed for a pass; there is no API to move the bar mid-pass. */
typedef struct {
    int min_support;                /* >= 2: consolidation is repetition */
    int min_distinct_sources;       /* 1..min_support */
    int min_mean_significance_milli;/* 0..1000, on effective significance */
    int similarity_milli;           /* 1..1000 Jaccard threshold */
    int64_t half_life_ticks;        /* > 0 */
    int forget_threshold_milli;     /* 0..1000 effective-significance floor */
    int64_t forget_min_age_ticks;   /* >= 0 */
} McPolicy;

typedef enum {
    MC_CANDIDATE_PROPOSED = 1       /* the only status emitted, ever */
} McCandidateStatus;

typedef struct {
    char representative_text[MC_TEXT_MAX]; /* highest-effective member */
    uint32_t representative_id;
    uint32_t member_ids[MC_MAX_MEMBERS];   /* ascending */
    int member_count;
    int distinct_sources;
    int mean_effective_milli;
    int confidence_milli;           /* bounded, capped below certainty */
    McCandidateStatus status;
    int64_t first_seen;
    int64_t last_seen;
    int total_recalls;
} McCandidate;

typedef struct {
    uint32_t episode_id;
    int64_t forgotten_at;           /* the pass tick */
    int effective_milli;            /* at forgetting time */
    char reason[32];                /* "decayed-unrecalled" */
} McTombstone;

typedef struct {
    int input_count;
    int cluster_count;              /* all clusters formed, incl. singletons */
    int candidate_count;
    int candidate_member_count;
    int forgotten_count;
    int retained_count;
    int protected_count;            /* candidate members exempt from forgetting */
    /* input == candidate_member_count + forgotten + retained, exactly. */
    McCandidate candidates[MC_MAX_CLUSTERS]; /* confidence desc, rep id asc */
    McTombstone tombstones[MC_MAX_EPISODES]; /* episode id asc */
} McReport;

/* Effective significance: base decayed by age (integer half-life,
 * linear within a period) plus a capped recall boost
 * (+50/recall, max +200), total capped at 1000.
 * MC_OK and *out_milli set, or an error with *out_milli untouched. */
McStatus mc_effective_significance(const McEpisode* ep, int64_t now,
                                   int64_t half_life_ticks, int* out_milli);

/* One consolidation pass. Deterministic in the episode set: input
 * order does not change the report. On any error *out is untouched. */
McStatus mc_consolidate(const McEpisode* episodes, int count, int64_t now,
                        const McPolicy* policy, McReport* out);

/* Deterministic replay pick (replaces random replay): highest
 * effective significance, ties to the lowest id. An empty set is
 * MC_ERR_INVALID. On error *out_id is untouched. */
McStatus mc_replay_pick(const McEpisode* episodes, int count, int64_t now,
                        int64_t half_life_ticks, uint32_t* out_id);

#endif
