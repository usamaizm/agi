#include "memory_consolidation.h"

#include <string.h>

#define MC_MAX_TOKENS 32
#define MC_TOKEN_MAX 24
#define MC_RECALL_BOOST_MILLI 50
#define MC_RECALL_BOOST_CAP_MILLI 200
#define MC_CONFIDENCE_CAP_MILLI 950

typedef struct {
    char tokens[MC_MAX_TOKENS][MC_TOKEN_MAX];
    int count;
} TokenSet;

typedef struct {
    TokenSet seed;                  /* lowest-id member's tokens */
    int member_idx[MC_MAX_MEMBERS]; /* indices into sorted order */
    int member_count;
} Cluster;

static int bounded_nonempty(const char* s, size_t cap) {
    const char* nul = memchr(s, '\0', cap);
    return nul != NULL && nul != s;
}

static int episode_valid(const McEpisode* ep, int64_t now) {
    return ep->id != 0 &&
           bounded_nonempty(ep->source, MC_SOURCE_MAX) &&
           bounded_nonempty(ep->text, MC_TEXT_MAX) &&
           ep->significance_milli >= 0 && ep->significance_milli <= 1000 &&
           ep->recall_count >= 0 && ep->timestamp <= now;
}

static int policy_valid(const McPolicy* p) {
    return p->min_support >= 2 &&
           p->min_distinct_sources >= 1 &&
           p->min_distinct_sources <= p->min_support &&
           p->min_mean_significance_milli >= 0 &&
           p->min_mean_significance_milli <= 1000 &&
           p->similarity_milli >= 1 && p->similarity_milli <= 1000 &&
           p->half_life_ticks > 0 &&
           p->forget_threshold_milli >= 0 &&
           p->forget_threshold_milli <= 1000 &&
           p->forget_min_age_ticks >= 0;
}

McStatus mc_effective_significance(const McEpisode* ep, int64_t now,
                                   int64_t half_life_ticks, int* out_milli) {
    if (!ep || !out_milli || half_life_ticks <= 0 ||
        !episode_valid(ep, now)) {
        return MC_ERR_INVALID;
    }
    int64_t age = now - ep->timestamp;
    int64_t periods = age / half_life_ticks;
    int base = ep->significance_milli;
    int decayed;
    if (periods >= 10) {
        decayed = 0;
    } else {
        int hi = base >> (int)periods;
        int lo = base >> ((int)periods + 1);
        int64_t rem = age % half_life_ticks;
        decayed = hi - (int)(((int64_t)(hi - lo) * rem) / half_life_ticks);
    }
    int boost = ep->recall_count * MC_RECALL_BOOST_MILLI;
    if (boost > MC_RECALL_BOOST_CAP_MILLI) boost = MC_RECALL_BOOST_CAP_MILLI;
    int eff = decayed + boost;
    if (eff > 1000) eff = 1000;
    *out_milli = eff;
    return MC_OK;
}

/* Normalized token set: lowercase alphanumerics, unique, sorted.
 * Returns 0 when the text yields no token or too many distinct
 * tokens / an over-long token (fail closed, never truncate). */
static int tokenize(const char* text, TokenSet* out) {
    memset(out, 0, sizeof(*out));
    char cur[MC_TOKEN_MAX];
    int cur_len = 0;
    for (const char* p = text;; p++) {
        char c = *p;
        int alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9');
        if (alnum) {
            if (cur_len >= MC_TOKEN_MAX - 1) return 0;
            cur[cur_len++] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
            continue;
        }
        if (cur_len > 0) {
            cur[cur_len] = '\0';
            cur_len = 0;
            int seen = 0;
            for (int i = 0; i < out->count; i++) {
                if (strcmp(out->tokens[i], cur) == 0) { seen = 1; break; }
            }
            if (!seen) {
                if (out->count >= MC_MAX_TOKENS) return 0;
                memcpy(out->tokens[out->count++], cur, strlen(cur) + 1);
            }
        }
        if (c == '\0') break;
    }
    if (out->count == 0) return 0;
    for (int i = 0; i < out->count; i++) {
        for (int j = i + 1; j < out->count; j++) {
            if (strcmp(out->tokens[j], out->tokens[i]) < 0) {
                char tmp[MC_TOKEN_MAX];
                memcpy(tmp, out->tokens[i], MC_TOKEN_MAX);
                memcpy(out->tokens[i], out->tokens[j], MC_TOKEN_MAX);
                memcpy(out->tokens[j], tmp, MC_TOKEN_MAX);
            }
        }
    }
    return 1;
}

static int jaccard_milli(const TokenSet* a, const TokenSet* b) {
    int i = 0, j = 0, inter = 0;
    while (i < a->count && j < b->count) {
        int cmp = strcmp(a->tokens[i], b->tokens[j]);
        if (cmp == 0) { inter++; i++; j++; }
        else if (cmp < 0) i++;
        else j++;
    }
    int uni = a->count + b->count - inter;
    return uni == 0 ? 0 : (inter * 1000) / uni;
}

McStatus mc_consolidate(const McEpisode* episodes, int count, int64_t now,
                        const McPolicy* policy, McReport* out) {
    if (!policy || !out || count < 0 || count > MC_MAX_EPISODES ||
        (count > 0 && !episodes) || !policy_valid(policy)) {
        return MC_ERR_INVALID;
    }

    /* Deterministic order: ascending episode id. */
    int order[MC_MAX_EPISODES];
    for (int i = 0; i < count; i++) {
        if (!episode_valid(&episodes[i], now)) return MC_ERR_INVALID;
        order[i] = i;
    }
    for (int i = 0; i < count; i++) {
        for (int j = i + 1; j < count; j++) {
            if (episodes[order[j]].id < episodes[order[i]].id) {
                int t = order[i]; order[i] = order[j]; order[j] = t;
            }
        }
        if (i > 0 && episodes[order[i]].id == episodes[order[i - 1]].id) {
            return MC_ERR_INVALID; /* duplicate id */
        }
    }

    TokenSet sets[MC_MAX_EPISODES];
    int effective[MC_MAX_EPISODES];
    for (int i = 0; i < count; i++) {
        const McEpisode* ep = &episodes[order[i]];
        if (!tokenize(ep->text, &sets[i])) return MC_ERR_INVALID;
        if (mc_effective_significance(ep, now, policy->half_life_ticks,
                                      &effective[i]) != MC_OK) {
            return MC_ERR_INVALID;
        }
    }

    /* Static scratch: a pass is single-threaded, like the stock
     * module states; every used cluster is fully reinitialized. */
    static Cluster clusters[MC_MAX_CLUSTERS];
    int cluster_count = 0;
    for (int i = 0; i < count; i++) {
        int placed = -1;
        for (int c = 0; c < cluster_count; c++) {
            if (jaccard_milli(&sets[i], &clusters[c].seed) >=
                policy->similarity_milli) {
                placed = c;
                break;
            }
        }
        if (placed < 0) {
            if (cluster_count >= MC_MAX_CLUSTERS) return MC_ERR_CAPACITY;
            placed = cluster_count++;
            clusters[placed].seed = sets[i];
            clusters[placed].member_count = 0;
        }
        if (clusters[placed].member_count >= MC_MAX_MEMBERS) {
            return MC_ERR_CAPACITY;
        }
        clusters[placed].member_idx[clusters[placed].member_count++] = i;
    }

    McReport report;
    memset(&report, 0, sizeof(report));
    report.input_count = count;
    report.cluster_count = cluster_count;

    int in_candidate[MC_MAX_EPISODES] = {0};
    for (int c = 0; c < cluster_count; c++) {
        Cluster* cl = &clusters[c];
        if (cl->member_count < policy->min_support) continue;

        int distinct = 0, sum_eff = 0, total_recalls = 0;
        int rep = cl->member_idx[0];
        int64_t first = episodes[order[rep]].timestamp;
        int64_t last = first;
        for (int m = 0; m < cl->member_count; m++) {
            int idx = cl->member_idx[m];
            const McEpisode* ep = &episodes[order[idx]];
            sum_eff += effective[idx];
            total_recalls += ep->recall_count;
            if (ep->timestamp < first) first = ep->timestamp;
            if (ep->timestamp > last) last = ep->timestamp;
            if (effective[idx] > effective[rep]) rep = idx;
            int seen = 0;
            for (int n = 0; n < m; n++) {
                if (strcmp(episodes[order[cl->member_idx[n]]].source,
                           ep->source) == 0) { seen = 1; break; }
            }
            if (!seen) distinct++;
        }
        int mean_eff = sum_eff / cl->member_count;
        if (distinct < policy->min_distinct_sources ||
            mean_eff < policy->min_mean_significance_milli) {
            continue; /* repetition without corroboration stays episodic */
        }

        McCandidate* cand = &report.candidates[report.candidate_count++];
        const McEpisode* rep_ep = &episodes[order[rep]];
        memcpy(cand->representative_text, rep_ep->text, MC_TEXT_MAX);
        cand->representative_id = rep_ep->id;
        cand->member_count = cl->member_count;
        for (int m = 0; m < cl->member_count; m++) {
            int idx = cl->member_idx[m];
            cand->member_ids[m] = episodes[order[idx]].id;
            in_candidate[idx] = 1;
        }
        cand->distinct_sources = distinct;
        cand->mean_effective_milli = mean_eff;
        int conf = mean_eff / 2;
        int src_bonus = distinct - 1; if (src_bonus > 4) src_bonus = 4;
        int sup_bonus = cl->member_count - 1; if (sup_bonus > 6) sup_bonus = 6;
        conf += src_bonus * 75 + sup_bonus * 25;
        if (conf > MC_CONFIDENCE_CAP_MILLI) conf = MC_CONFIDENCE_CAP_MILLI;
        cand->confidence_milli = conf;
        cand->status = MC_CANDIDATE_PROPOSED;
        cand->first_seen = first;
        cand->last_seen = last;
        cand->total_recalls = total_recalls;
        report.candidate_member_count += cl->member_count;
        report.protected_count += cl->member_count;
    }

    /* Candidates: confidence desc, representative id asc. */
    for (int i = 0; i < report.candidate_count; i++) {
        for (int j = i + 1; j < report.candidate_count; j++) {
            McCandidate* a = &report.candidates[i];
            McCandidate* b = &report.candidates[j];
            if (b->confidence_milli > a->confidence_milli ||
                (b->confidence_milli == a->confidence_milli &&
                 b->representative_id < a->representative_id)) {
                McCandidate tmp = *a; *a = *b; *b = tmp;
            }
        }
    }

    /* Forgetting: decayed, unrecalled, old enough, and not protected
     * by consolidation. Tombstoned, never silently deleted. */
    for (int i = 0; i < count; i++) {
        if (in_candidate[i]) continue;
        const McEpisode* ep = &episodes[order[i]];
        int64_t age = now - ep->timestamp;
        if (effective[i] < policy->forget_threshold_milli &&
            ep->recall_count == 0 && age >= policy->forget_min_age_ticks) {
            McTombstone* t = &report.tombstones[report.forgotten_count++];
            t->episode_id = ep->id;
            t->forgotten_at = now;
            t->effective_milli = effective[i];
            memcpy(t->reason, "decayed-unrecalled",
                   sizeof("decayed-unrecalled"));
        } else {
            report.retained_count++;
        }
    }

    *out = report;
    return MC_OK;
}

McStatus mc_replay_pick(const McEpisode* episodes, int count, int64_t now,
                        int64_t half_life_ticks, uint32_t* out_id) {
    if (!episodes || !out_id || count <= 0 || count > MC_MAX_EPISODES ||
        half_life_ticks <= 0) {
        return MC_ERR_INVALID;
    }
    int best_eff = -1;
    uint32_t best_id = 0;
    for (int i = 0; i < count; i++) {
        int eff = 0;
        if (mc_effective_significance(&episodes[i], now, half_life_ticks,
                                      &eff) != MC_OK) {
            return MC_ERR_INVALID;
        }
        if (eff > best_eff ||
            (eff == best_eff && episodes[i].id < best_id)) {
            best_eff = eff;
            best_id = episodes[i].id;
        }
    }
    *out_id = best_id;
    return MC_OK;
}
