/*
 * chain_search.c — verifier-guided beam search over ACCEPTED
 * assertion chains. See chain_search.h for the contract.
 *
 * The verifier is the per-hop process score: an ACCEPTED,
 * uncontested hop contributes confidence x source-calibration
 * factor; anything else contributes nothing because it is never
 * expanded. Search volume never outruns that score — the beam
 * keeps only the highest-scored partial chains, and the budget
 * governor caps total expansions regardless of difficulty.
 */

#include "chain_search.h"
#include "memory_safety.h"

#include "knowledge_graph.h"

#include <math.h>
#include <string.h>

#define SEARCH_MAX_EDGES 16 /* outgoing edges considered per node */

typedef struct {
    char nodes[CHAIN_SEARCH_MAX_HOPS + 1][64];
    uint64_t premise_ids[CHAIN_SEARCH_MAX_HOPS];
    float hop_scores[CHAIN_SEARCH_MAX_HOPS];
    int hops;
    float score; /* product of hop scores x 0.9^(hops-1) */
} Partial;

static int config_valid(const ChainSearchConfig* cfg) {
    return cfg && cfg->beam_width >= 1 &&
           cfg->beam_width <= CHAIN_SEARCH_MAX_BEAM &&
           cfg->max_hops >= 1 && cfg->max_hops <= CHAIN_SEARCH_MAX_HOPS &&
           cfg->max_expansions >= 1 &&
           cfg->max_expansions <= CHAIN_SEARCH_MAX_EXPANSIONS &&
           cfg->impasse_count >= 0 && cfg->conflict_count >= 0 &&
           isfinite(cfg->verify_threshold) &&
           cfg->verify_threshold > 0.0f && cfg->verify_threshold <= 1.0f;
}

int chain_search_budget(const ChainSearchConfig* cfg) {
    if (!config_valid(cfg)) return -1;
    long budget = cfg->max_expansions / 4;
    budget += (long)cfg->impasse_count * (cfg->max_expansions / 8);
    budget += (long)cfg->conflict_count * (cfg->max_expansions / 8);
    if (budget < 1) budget = 1;
    if (budget > cfg->max_expansions) budget = cfg->max_expansions;
    return (int)budget;
}

static float clamp01(float v) {
    if (!isfinite(v) || v < 0.0f) return 0.0f;
    return v > 1.0f ? 1.0f : v;
}

/* Same contested rule as reasoning_consult_chain: a disputed exact
 * twin, or an accepted/disputed negated twin, makes the hop
 * unusable. Conflict breaks the chain; it is never averaged in. */
static int hop_contested(const char* subject, const char* predicate,
                         const char* object) {
    Assertion twins[1];
    if (kg_assert_query_all(subject, predicate, object, ASSERT_DISPUTED,
                            twins, 1) > 0) return 1;
    char not_predicate[40];
    size_t len = strlen(predicate);
    if (len + 5 > sizeof(not_predicate)) return 1; /* fail closed */
    memcpy(not_predicate, "NOT ", 4);
    memcpy(not_predicate + 4, predicate, len + 1);
    if (kg_assert_query_all(subject, not_predicate, object,
                            ASSERT_ACCEPTED, twins, 1) > 0) return 1;
    if (kg_assert_query_all(subject, not_predicate, object,
                            ASSERT_DISPUTED, twins, 1) > 0) return 1;
    return 0;
}

static float hop_process_score(const Assertion* edge,
                               const ChainSearchConfig* cfg) {
    float factor = 1.0f; /* neutral when no calibration record */
    if (cfg->brier_for_source) {
        float brier = cfg->brier_for_source(edge->source_id, cfg->brier_ctx);
        if (isfinite(brier) && brier >= 0.0f) {
            factor = 1.0f - clamp01(brier);
            if (factor < 0.05f) factor = 0.05f;
        }
    }
    return clamp01(edge->confidence) * factor;
}

static int path_contains(const Partial* p, const char* node) {
    for (int i = 0; i <= p->hops; ++i)
        if (strcmp(p->nodes[i], node) == 0) return 1;
    return 0;
}

/* Insert into a score-sorted candidate list, deduplicating by
 * endpoint (keep the stronger partial to the same node). Returns
 * the new count; *pruned counts candidates cut by the beam. */
static int candidate_insert(Partial* list, int count, int capacity,
                            const Partial* cand, int* pruned) {
    for (int i = 0; i < count; ++i) {
        if (strcmp(list[i].nodes[list[i].hops],
                   cand->nodes[cand->hops]) == 0) {
            if (cand->score > list[i].score) list[i] = *cand;
            return count;
        }
    }
    if (count >= capacity) {
        /* Replace the weakest only if strictly stronger. */
        int weakest = 0;
        for (int i = 1; i < count; ++i)
            if (list[i].score < list[weakest].score) weakest = i;
        (*pruned)++;
        if (cand->score > list[weakest].score) list[weakest] = *cand;
        return count;
    }
    list[count] = *cand;
    return count + 1;
}

int chain_search_run(const char* subject, const char* predicate,
                     const char* object, const ChainSearchConfig* cfg,
                     ChainSearchResult* out) {
    if (!subject || !predicate || !object || !out ||
        subject[0] == '\0' || predicate[0] == '\0' || object[0] == '\0' ||
        strlen(subject) >= 64 || strlen(predicate) >= 32 ||
        strlen(object) >= 64 || !config_valid(cfg)) return -1;

    memset(out, 0, sizeof(*out));
    out->expansions_budget = chain_search_budget(cfg);

    /* Only is_a/causes are transitive; a self-chain proves nothing.
     * Both abstain after search (zero expansions spent). */
    if ((strcmp(predicate, "is_a") != 0 &&
         strcmp(predicate, "causes") != 0) ||
        strcmp(subject, object) == 0) {
        out->abstained_after_search = 1;
        return 0;
    }

    Partial beam[CHAIN_SEARCH_MAX_BEAM];
    int beam_count = 1;
    memset(&beam[0], 0, sizeof(beam[0]));
    safe_strcpy(beam[0].nodes[0], subject, sizeof(beam[0].nodes[0]));
    beam[0].hops = 0;
    beam[0].score = 1.0f;

    Partial best;
    int have_best = 0;
    memset(&best, 0, sizeof(best));

    for (int depth = 0; depth < cfg->max_hops && beam_count > 0; ++depth) {
        Partial next[CHAIN_SEARCH_MAX_BEAM];
        int next_count = 0;
        for (int b = 0; b < beam_count; ++b) {
            if (out->expansions_used >= out->expansions_budget) {
                out->budget_exhausted = 1;
                break;
            }
            out->expansions_used++;
            Assertion edges[SEARCH_MAX_EDGES];
            int n = kg_assert_query_all(beam[b].nodes[beam[b].hops],
                                        predicate, NULL, ASSERT_ACCEPTED,
                                        edges, SEARCH_MAX_EDGES);
            if (n < 0) return -1;
            for (int i = 0; i < n; ++i) {
                /* Duplicate edge to same object: strongest record
                 * per source set wins, earliest on ties — the same
                 * domination rule as the shortest-chain consult. */
                int dominated = 0;
                for (int j = 0; j < n; ++j) {
                    if (j == i ||
                        strcmp(edges[j].object, edges[i].object) != 0)
                        continue;
                    if (edges[j].confidence > edges[i].confidence ||
                        (edges[j].confidence == edges[i].confidence && j < i)) {
                        dominated = 1;
                        break;
                    }
                }
                if (dominated) continue;
                if (path_contains(&beam[b], edges[i].object)) continue;
                if (hop_contested(edges[i].subject, predicate,
                                  edges[i].object)) {
                    out->contested_skipped++;
                    continue;
                }
                Partial cand = beam[b];
                float hop = hop_process_score(&edges[i], cfg);
                cand.hop_scores[cand.hops] = hop;
                cand.premise_ids[cand.hops] = edges[i].id;
                cand.hops++;
                safe_strcpy(cand.nodes[cand.hops], edges[i].object, sizeof(cand.nodes[cand.hops]));
                cand.score = hop;
                for (int h = 0; h < cand.hops - 1; ++h)
                    cand.score *= cand.hop_scores[h];
                for (int h = 1; h < cand.hops; ++h) cand.score *= 0.9f;
                cand.score = clamp01(cand.score);

                if (strcmp(edges[i].object, object) == 0) {
                    if (!have_best || cand.score > best.score) {
                        best = cand;
                        have_best = 1;
                    }
                    continue;
                }
                if (cand.hops < cfg->max_hops)
                    next_count = candidate_insert(next, next_count,
                                                  cfg->beam_width, &cand,
                                                  &out->pruned);
            }
        }
        if (out->budget_exhausted) break;
        memcpy(beam, next, sizeof(Partial) * (size_t)next_count);
        beam_count = next_count;
    }

    if (!have_best) {
        out->abstained_after_search = 1;
        return 0;
    }
    out->found = 1;
    out->hop_count = best.hops;
    out->strength = best.score;
    out->verified = best.score >= cfg->verify_threshold ? 1 : 0;
    for (int h = 0; h < best.hops; ++h) {
        out->premise_ids[h] = best.premise_ids[h];
        out->hop_scores[h] = best.hop_scores[h];
    }
    for (int h = 0; h <= best.hops; ++h)
        safe_strcpy(out->nodes[h], best.nodes[h], sizeof(out->nodes[h]));
    return 0;
}
