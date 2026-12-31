#include "reasoning.h"
#include "memory_safety.h"
#include "knowledge_graph.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>

static float clamp_probability(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static int valid_counts(const ReasoningState* r) {
    return r && r->inference_count >= 0 && r->inference_count <= MAX_INFERENCES &&
           r->conclusion_count >= 0 && r->conclusion_count <= MAX_CONCLUSIONS &&
           r->chain_count >= 0 && r->chain_count <= MAX_CHAINS &&
           r->hypothesis_count >= 0 && r->hypothesis_count <= MAX_HYPOTHESES &&
           r->evidence_count >= 0 && r->evidence_count <= MAX_EVIDENCE &&
           r->adv_conclusion_count >= 0 &&
           r->adv_conclusion_count <= MAX_ADVANCED_CONCLUSIONS;
}

void reasoning_infer(ReasoningState* r, const char* premise, const char* conclusion, float confidence) {
    if (!r || !premise || !conclusion || premise[0] == '\0' ||
        conclusion[0] == '\0' || strlen(premise) >= sizeof(r->inferences[0].premise) ||
        strlen(conclusion) >= sizeof(r->inferences[0].conclusion) ||
        !isfinite(confidence) || r->inference_count < 0 ||
        r->inference_count >= MAX_INFERENCES) return;

    strncpy(r->inferences[r->inference_count].premise, premise, 63);
    r->inferences[r->inference_count].premise[63] = '\0';
    strncpy(r->inferences[r->inference_count].conclusion, conclusion, 63);
    r->inferences[r->inference_count].conclusion[63] = '\0';
    if (confidence < 0.0f) confidence = 0.0f;
    if (confidence > 1.0f) confidence = 1.0f;
    r->inferences[r->inference_count].confidence = confidence;
    r->inferences[r->inference_count].timestamp = time(NULL);
    r->inference_count++;
}

void reasoning_draw_conclusions(ReasoningState* r) {
    if (!r || r->inference_count < 0 || r->inference_count > MAX_INFERENCES ||
        r->conclusion_count < 0 || r->conclusion_count > MAX_CONCLUSIONS) return;

    /* Conclusions may only originate in explicit, recorded inferences.
     * Fact counts and training-iteration counts are not evidence for claims. */
    for (int i = 0; i < r->inference_count && r->conclusion_count < MAX_CONCLUSIONS; i++) {
        const Inference* inference = &r->inferences[i];
        if (!isfinite(inference->confidence) || inference->confidence <= 0.6f ||
            inference->premise[0] == '\0' || inference->conclusion[0] == '\0') continue;

        int exists = 0;
        for (int j = 0; j < r->conclusion_count; j++) {
            if (r->conclusions[j].source_inference == i ||
                strcmp(r->conclusions[j].conclusion, inference->conclusion) == 0) {
                exists = 1;
                break;
            }
        }
        if (exists) continue;

        Conclusion* conclusion = &r->conclusions[r->conclusion_count++];
        strncpy(conclusion->conclusion, inference->conclusion,
                sizeof(conclusion->conclusion) - 1);
        conclusion->conclusion[sizeof(conclusion->conclusion) - 1] = '\0';
        conclusion->confidence = inference->confidence;
        conclusion->source_inference = i;
        conclusion->timestamp = time(NULL);
    }
}

void reasoning_build_chain(ReasoningState* r) {
    if (!valid_counts(r) || r->inference_count < 2 ||
        r->chain_count >= MAX_CHAINS) return;

    for (int start = 0; start < r->inference_count && r->chain_count < MAX_CHAINS; ++start) {
        const Inference* first = &r->inferences[start];
        if (!isfinite(first->confidence) || first->confidence <= 0.5f ||
            first->premise[0] == '\0' || first->conclusion[0] == '\0') continue;

        InferenceChain candidate = {0};
        bool used[MAX_INFERENCES] = {false};
        int current = start;
        float strength = 1.0f;

        while (current >= 0 && candidate.length < 32) {
            const Inference* item = &r->inferences[current];
            if (used[current] || !isfinite(item->confidence) ||
                item->confidence <= 0.5f || item->conclusion[0] == '\0') break;
            used[current] = true;
            strncpy(candidate.chain[candidate.length], item->conclusion,
                    sizeof(candidate.chain[candidate.length]) - 1);
            candidate.chain[candidate.length][sizeof(candidate.chain[0]) - 1] = '\0';
            ++candidate.length;
            strength *= item->confidence;

            int next = -1;
            float next_confidence = 0.5f;
            for (int j = 0; j < r->inference_count; ++j) {
                const Inference* possible = &r->inferences[j];
                if (used[j] || strcmp(possible->premise, item->conclusion) != 0 ||
                    !isfinite(possible->confidence) || possible->confidence <= 0.5f ||
                    possible->confidence <= next_confidence) continue;
                next = j;
                next_confidence = possible->confidence;
            }
            current = next;
        }

        if (candidate.length < 2) continue;
        candidate.strength = strength;
        int duplicate = 0;
        for (int i = 0; i < r->chain_count && !duplicate; ++i) {
            if (r->chains[i].length != candidate.length) continue;
            duplicate = 1;
            for (int j = 0; j < candidate.length; ++j) {
                if (strcmp(r->chains[i].chain[j], candidate.chain[j]) != 0) {
                    duplicate = 0;
                    break;
                }
            }
        }
        if (!duplicate) r->chains[r->chain_count++] = candidate;
    }
}

void reasoning_init(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    if (!r) return;
    memset(r, 0, sizeof(*r));
    r->thought_count = 0;
    r->current_thought = 0;
    r->inference_count = 0;
    r->conclusion_count = 0;
    r->chain_count = 0;
    r->reasoning_depth = 0.5f;
    r->logic_confidence = 0.5f;

    /* Hypothesis/evidence side (formerly advanced_reasoning_init). */
    r->hypothesis_count = 0;
    r->active_hypothesis = -1;
    r->adv_conclusion_count = 0;
    r->evidence_count = 0;
    r->current_reasoning_mode = REASONING_DEDUCTIVE;
    r->deduction_threshold = 0.8f;
    r->induction_threshold = 0.6f;
    r->total_reasonings = 0;
    r->successful_reasonings = 0;

    /* Strategy tracking (formerly meta_reasoning_init). */
    r->strategy_count = 4;
    r->active_strategy = 0;
    r->meta_confidence = 0.5f;
    r->last_evaluation = time(NULL);

    strncpy(r->strategies[0].name, "deductive", 31);
    r->strategies[0].name[31] = '\0';
    r->strategies[0].effectiveness = 0.5f;
    r->strategies[0].use_count = 0;
    r->strategies[0].last_used = time(NULL);

    strncpy(r->strategies[1].name, "inductive", 31);
    r->strategies[1].name[31] = '\0';
    r->strategies[1].effectiveness = 0.5f;
    r->strategies[1].use_count = 0;
    r->strategies[1].last_used = time(NULL);

    strncpy(r->strategies[2].name, "abductive", 31);
    r->strategies[2].name[31] = '\0';
    r->strategies[2].effectiveness = 0.5f;
    r->strategies[2].use_count = 0;
    r->strategies[2].last_used = time(NULL);

    strncpy(r->strategies[3].name, "analogical", 31);
    r->strategies[3].name[31] = '\0';
    r->strategies[3].effectiveness = 0.5f;
    r->strategies[3].use_count = 0;
    r->strategies[3].last_used = time(NULL);

    reasoning_think(r, "initialized");
    reasoning_think(r, "ready_to_reason");
}

void reasoning_run(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    if (!valid_counts(r)) return;

    /* A module tick is deterministic bookkeeping, not a source of evidence
     * or permission to emit an action. Only explicit inputs create inferences. */
    reasoning_draw_conclusions(r);
    reasoning_build_chain(r);
}

void reasoning_cleanup(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    if (!r) return;
    printf("[Reasoning] Hypotheses: %d, Conclusions: %d, Evidence: %d\n",
           r->hypothesis_count, r->adv_conclusion_count, r->evidence_count);
    printf("[Reasoning] Total reasonings: %d, Success rate: %.2f%%\n",
           r->total_reasonings,
           r->total_reasonings > 0
               ? ((float)r->successful_reasonings * 100.0f / (float)r->total_reasonings) : 0.0f);
    if (r->strategy_count > 0 && r->strategy_count <= MAX_STRATEGIES &&
        r->active_strategy >= 0 && r->active_strategy < r->strategy_count) {
        printf("[Reasoning] Active strategy: %s (eff: %.2f)\n",
               r->strategies[r->active_strategy].name,
               r->strategies[r->active_strategy].effectiveness);
    }
}

/* Finding (9) — bounded retention for the consult path. The hypothesis,
 * evidence, and advanced-conclusion arrays are fixed-size, and every
 * reasoning_consult_query appends one hypothesis (plus evidence, plus
 * one conclusion when verified). Without retention the 17th consult
 * fails outright and the 9th verified consult reports verified=1 with
 * conclusion_index=-1. The adds below therefore evict the OLDEST entry
 * when full instead of failing: hypotheses, evidence, and conclusions
 * are a bounded working history, not an archive. Evicting a hypothesis
 * also retires its evidence (unscoped) and clears any conclusion
 * pointer to it; evicting evidence or conclusions touches nothing
 * else. A single consult attaches at most MAX_EVIDENCE items, so
 * eviction can never drop evidence the current consult just attached.
 */
static void reasoning_evict_oldest_hypothesis(ReasoningState* r) {
    if (!r || r->hypothesis_count <= 0) return;
    /* Compare pointers for equality only: relational comparisons between
     * an externally supplied source pointer and this array are undefined. */
    for (int i = 1; i < r->hypothesis_count; ++i)
        r->hypotheses[i - 1] = r->hypotheses[i];
    --r->hypothesis_count;
    for (int i = 0; i < r->evidence_count; ++i) {
        if (r->evidence[i].hypothesis_index == 0)
            r->evidence[i].hypothesis_index = -1;
        else if (r->evidence[i].hypothesis_index > 0)
            --r->evidence[i].hypothesis_index;
    }
    for (int i = 0; i < r->adv_conclusion_count; ++i) {
        ReasoningHypothesis* source = r->adv_conclusions[i].source_hypothesis;
        int source_index = -1;
        for (int j = 0; j <= r->hypothesis_count; ++j) {
            if (source == &r->hypotheses[j]) {
                source_index = j;
                break;
            }
        }
        if (source_index == 0)
            r->adv_conclusions[i].source_hypothesis = NULL;
        else if (source_index > 0)
            r->adv_conclusions[i].source_hypothesis =
                &r->hypotheses[source_index - 1];
    }
    if (r->active_hypothesis == 0) r->active_hypothesis = -1;
    else if (r->active_hypothesis > 0) --r->active_hypothesis;
}

static void reasoning_evict_oldest_evidence(ReasoningState* r) {
    if (!r || r->evidence_count <= 0) return;
    for (int i = 1; i < r->evidence_count; ++i)
        r->evidence[i - 1] = r->evidence[i];
    --r->evidence_count;
}

static void reasoning_evict_oldest_adv_conclusion(ReasoningState* r) {
    if (!r || r->adv_conclusion_count <= 0) return;
    for (int i = 1; i < r->adv_conclusion_count; ++i)
        r->adv_conclusions[i - 1] = r->adv_conclusions[i];
    --r->adv_conclusion_count;
}

int reasoning_add_hypothesis(ReasoningState* r, const char* claim, float confidence) {
    if (!r || !claim || claim[0] == '\0' ||
        strlen(claim) >= sizeof(r->hypotheses[0].claim) ||
        !isfinite(confidence) || !valid_counts(r)) return -1;
    if (r->hypothesis_count >= MAX_HYPOTHESES)
        reasoning_evict_oldest_hypothesis(r);
    ReasoningHypothesis* h = &r->hypotheses[r->hypothesis_count];
    memset(h, 0, sizeof(*h));
    strncpy(h->claim, claim, sizeof(h->claim) - 1);
    h->confidence = clamp_probability(confidence);
    h->created_at = time(NULL);
    ++r->hypothesis_count;
    return r->hypothesis_count - 1;
}

int reasoning_add_evidence(ReasoningState* r, const char* description, float weight) {
    if (!r || !description || description[0] == '\0' || !isfinite(weight) ||
        weight < 0.0f || weight > 1.0f ||
        !valid_counts(r)) return -1;
    if (r->evidence_count >= MAX_EVIDENCE)
        reasoning_evict_oldest_evidence(r);
    Evidence* e = &r->evidence[r->evidence_count];
    memset(e, 0, sizeof(*e));
    strncpy(e->description, description, sizeof(e->description) - 1);
    e->weight = weight;
    e->timestamp = time(NULL);
    e->hypothesis_index = -1;
    e->supports = 0;
    ++r->evidence_count;
    return r->evidence_count - 1;
}

int reasoning_add_evidence_for_hypothesis(ReasoningState* r, int hypothesis_index,
                                          const char* description, float weight,
                                          bool supports) {
    if (!valid_counts(r) || hypothesis_index < 0 ||
        hypothesis_index >= r->hypothesis_count) return -1;
    int index = reasoning_add_evidence(r, description, weight);
    if (index < 0) return -1;
    r->evidence[index].hypothesis_index = hypothesis_index;
    r->evidence[index].supports = supports ? 1 : -1;
    return index;
}

int reasoning_add_adv_conclusion(ReasoningState* r, const char* statement,
                                 AdvancedReasoningType type, float certainty) {
    if (!r || !statement || statement[0] == '\0' || !isfinite(certainty) ||
        type < REASONING_DEDUCTIVE || type > REASONING_CAUSAL ||
        !valid_counts(r)) return -1;
    if (r->adv_conclusion_count >= MAX_ADVANCED_CONCLUSIONS)
        reasoning_evict_oldest_adv_conclusion(r);
    AdvancedConclusion* c = &r->adv_conclusions[r->adv_conclusion_count];
    memset(c, 0, sizeof(*c));
    strncpy(c->statement, statement, sizeof(c->statement) - 1);
    c->type = type;
    c->certainty = clamp_probability(certainty);
    c->timestamp = time(NULL);
    ++r->adv_conclusion_count;
    return r->adv_conclusion_count - 1;
}

int reasoning_verify_hypothesis(ReasoningState* r, int hypothesis_index) {
    if (!valid_counts(r) || hypothesis_index < 0 ||
        hypothesis_index >= r->hypothesis_count) return -1;

    ReasoningHypothesis* h = &r->hypotheses[hypothesis_index];
    float support = 0.0f;
    float contradiction = 0.0f;
    int support_count = 0;
    int contradiction_count = 0;

    for (int i = 0; i < r->evidence_count; ++i) {
        const Evidence* e = &r->evidence[i];
        if (e->hypothesis_index != hypothesis_index ||
            (e->supports != 1 && e->supports != -1) ||
            !isfinite(e->weight) || e->weight < 0.0f || e->weight > 1.0f) continue;
        if (e->supports > 0) {
            support += e->weight;
            ++support_count;
        } else {
            contradiction += e->weight;
            ++contradiction_count;
        }
    }

    h->support_count = support_count;
    h->contradiction_count = contradiction_count;
    h->confidence = clamp_probability(0.5f + support - contradiction);
    float threshold = isfinite(r->deduction_threshold)
        ? clamp_probability(r->deduction_threshold) : 0.8f;
    h->verified = support_count > 0 && support >= threshold &&
                  support > contradiction && contradiction < 0.2f;
    return h->verified ? 0 : -1;
}

/* Milestone C (design §7.2): consult the canonical assertion store
 * about "<subject> <predicate> <object>". Supporting assertions become
 * supports=1 evidence (weight = assertion confidence); negated twins
 * ("NOT <predicate>") and functional-conflict twins (same subject and
 * predicate, different object, for is_a/means) become supports=-1
 * evidence. The hypothesis is verified with the inherited thresholds
 * (unchanged); a verified hypothesis is recorded as an
 * AdvancedConclusion via reasoning_deduct. Reads the store; writes
 * only reasoning state. No matching assertions means not verified,
 * no conclusion, premise_count 0. */
#define REASONING_CONSULT_MAX_EVIDENCE 16

    /* Multiple records from one provenance source are not independent
 * corroboration. Keep the strongest record per (source_type, source_id)
 * for this claim; ties retain the earliest assertion for determinism. */
static int assertion_is_best_for_source(const Assertion *records, int count,
                                        int index) {
    if (!records || count < 0 || index < 0 || index >= count) return 0;
    for (int i = 0; i < count; ++i) {
        if (i == index ||
            records[i].source_type != records[index].source_type ||
            strcmp(records[i].source_id, records[index].source_id) != 0) {
            continue;
        }
        if (records[i].confidence > records[index].confidence ||
            (records[i].confidence == records[index].confidence && i < index)) {
            return 0;
        }
    }
    return 1;
}

int reasoning_consult_query(ReasoningState* r, const char* subject,
                            const char* predicate, const char* object,
                            ReasoningAnswer* out) {
    if (!r || !subject || !predicate || !object || !out ||
        subject[0] == '\0' || predicate[0] == '\0' || object[0] == '\0' ||
        strlen(subject) >= 64 || strlen(predicate) >= 32 ||
        strlen(object) >= 64) return -1;

    memset(out, 0, sizeof(*out));
    out->verified = 0;
    out->conclusion_index = -1;
    out->premise_count = 0;
    out->support = 0.0f;
    out->contradiction = 0.0f;

/* (a) Supporting assertions plus their contradicting twins. A
     * failed store query fails the consult (kg_assert_query_all only
     * fails on bad input, which these call sites cannot produce). */
    Assertion supporting[REASONING_CONSULT_MAX_EVIDENCE];
    Assertion contradicting[REASONING_CONSULT_MAX_EVIDENCE];
    /* Only ACCEPTED assertions are positive evidence. PROPOSED assertions
     * are not yet endorsed; DISPUTED assertions are uncertainty/conflict,
     * never support. Keep those lifecycle states explicit in every query. */
    int support_count = kg_assert_query_all(subject, predicate, object,
                                            ASSERT_ACCEPTED, supporting,
                                            REASONING_CONSULT_MAX_EVIDENCE);
    if (support_count < 0) return -1;

    int contra_count = 0;
    int n = kg_assert_query_all(subject, predicate, object, ASSERT_DISPUTED,
                                contradicting,
                                REASONING_CONSULT_MAX_EVIDENCE);
    if (n < 0) return -1;
    contra_count = n;

    char not_predicate[40];
    snprintf(not_predicate, sizeof(not_predicate), "NOT %s", predicate);
    Assertion negated[REASONING_CONSULT_MAX_EVIDENCE];
    n = kg_assert_query_all(subject, not_predicate, object, ASSERT_ACCEPTED,
                            negated, REASONING_CONSULT_MAX_EVIDENCE);
    if (n < 0) return -1;
    for (int i = 0; i < n && contra_count < REASONING_CONSULT_MAX_EVIDENCE; ++i)
        contradicting[contra_count++] = negated[i];

    n = kg_assert_query_all(subject, not_predicate, object, ASSERT_DISPUTED,
                            negated, REASONING_CONSULT_MAX_EVIDENCE);
    if (n < 0) return -1;
    for (int i = 0; i < n && contra_count < REASONING_CONSULT_MAX_EVIDENCE; ++i)
        contradicting[contra_count++] = negated[i];

    if (strcmp(predicate, "is_a") == 0 || strcmp(predicate, "means") == 0) {
        Assertion same[REASONING_CONSULT_MAX_EVIDENCE];
        n = kg_assert_query_all(subject, predicate, NULL, ASSERT_DISPUTED,
                                same, REASONING_CONSULT_MAX_EVIDENCE);
        if (n < 0) return -1;
        for (int i = 0; i < n &&
             contra_count < REASONING_CONSULT_MAX_EVIDENCE; ++i) {
            if (strcmp(same[i].object, object) == 0) continue;
            contradicting[contra_count++] = same[i];
        }
    }

    /* (b) Hypothesis "<subject> <predicate> <object>" at 0.5. */
    char claim[64];
    int claim_len = snprintf(claim, sizeof(claim), "%s %s %s",
                             subject, predicate, object);
    if (claim_len < 0 || (size_t)claim_len >= sizeof(claim)) return -1;
    int hyp = reasoning_add_hypothesis(r, claim, 0.5f);
    if (hyp < 0) return -1;

    /* (c) Attach supporting evidence (weight = assertion confidence)
     * and contradicting evidence (supports=-1). Only evidence that
     * was actually attached contributes to the answer sums and to the
     * premise list. */
    for (int i = 0; i < support_count; ++i) {
        if (!assertion_is_best_for_source(supporting, support_count, i)) continue;
        float weight = clamp_probability(supporting[i].confidence);
        char description[64];
        snprintf(description, sizeof(description), "assert#%llu: %s %s %s",
                 (unsigned long long)supporting[i].id,
                 supporting[i].subject, supporting[i].predicate,
                 supporting[i].object);
        if (reasoning_add_evidence_for_hypothesis(r, hyp, description,
                                                  weight, true) < 0) continue;
        out->support += weight;
        if (out->premise_count < 8)
            out->premise_ids[out->premise_count++] = supporting[i].id;
    }
    for (int i = 0; i < contra_count; ++i) {
        if (!assertion_is_best_for_source(contradicting, contra_count, i)) continue;
        float weight = clamp_probability(contradicting[i].confidence);
        char description[64];
        snprintf(description, sizeof(description), "assert#%llu: %s %s %s",
                 (unsigned long long)contradicting[i].id,
                 contradicting[i].subject, contradicting[i].predicate,
                 contradicting[i].object);
        if (reasoning_add_evidence_for_hypothesis(r, hyp, description,
                                                  weight, false) < 0) continue;
        out->contradiction += weight;
    }

    /* (d) Verify with the inherited thresholds, unchanged. */
    out->verified = (reasoning_verify_hypothesis(r, hyp) == 0) ? 1 : 0;

    /* (e) If verified, record an AdvancedConclusion whose
     * source_hypothesis points at this hypothesis. */
    if (out->verified) {
        if (reasoning_deduct(r, hyp) == 0)
            out->conclusion_index = r->adv_conclusion_count - 1;
        else
            out->conclusion_index = -1;
    }
    return 0;
}

/* A hop is unusable when its exact triple is DISPUTED or a negated
 * twin exists ACCEPTED or DISPUTED: conflict breaks the chain
 * instead of being averaged into it. */
static int chain_hop_contested(const char* subject, const char* predicate,
                               const char* object) {
    Assertion twins[1];
    if (kg_assert_query_all(subject, predicate, object, ASSERT_DISPUTED,
                            twins, 1) > 0) return 1;
    char not_predicate[40];
    snprintf(not_predicate, sizeof(not_predicate), "NOT %s", predicate);
    if (kg_assert_query_all(subject, not_predicate, object,
                            ASSERT_ACCEPTED, twins, 1) > 0) return 1;
    if (kg_assert_query_all(subject, not_predicate, object,
                            ASSERT_DISPUTED, twins, 1) > 0) return 1;
    return 0;
}

#define CHAIN_MAX_NODES 64
#define CHAIN_MAX_EDGES 16

int reasoning_consult_chain(ReasoningState* r, const char* subject,
                            const char* predicate, const char* object,
                            int max_hops, ReasoningChainAnswer* out) {
    if (!r || !subject || !predicate || !object || !out ||
        subject[0] == '\0' || predicate[0] == '\0' || object[0] == '\0' ||
        strlen(subject) >= 64 || strlen(predicate) >= 32 ||
        strlen(object) >= 64 ||
        max_hops < 1 || max_hops > REASONING_CHAIN_MAX_HOPS) return -1;
    char claim[64];
    int claim_len = snprintf(claim, sizeof(claim), "%s %s %s",
                             subject, predicate, object);
    if (claim_len < 0 || (size_t)claim_len >= sizeof(claim)) return -1;

    memset(out, 0, sizeof(*out));
    out->conclusion_index = -1;
    out->abstained = 1;

    /* Only is_a/causes are transitive (inference.c precedent); a
     * self-chain proves nothing. Both abstain, state untouched. */
    if ((strcmp(predicate, "is_a") != 0 &&
         strcmp(predicate, "causes") != 0) ||
        strcmp(subject, object) == 0) return 0;

    /* Breadth-first shortest path over ACCEPTED edges. Bounded:
     * 64 visited nodes, 16 outgoing edges per node in insertion
     * order; beyond that the consult abstains rather than guessing. */
    char names[CHAIN_MAX_NODES][64];
    int parent[CHAIN_MAX_NODES];
    int depth[CHAIN_MAX_NODES];
    uint64_t via_id[CHAIN_MAX_NODES];
    float via_conf[CHAIN_MAX_NODES];
    int node_count = 1;
    safe_strcpy(names[0], subject, sizeof(names[0]));
    parent[0] = -1;
    depth[0] = 0;
    int found_at = -1;
    for (int head = 0; head < node_count && found_at < 0; ++head) {
        if (depth[head] >= max_hops) continue;
        Assertion edges[CHAIN_MAX_EDGES];
        int n = kg_assert_query_all(names[head], predicate, NULL,
                                    ASSERT_ACCEPTED, edges,
                                    CHAIN_MAX_EDGES);
        if (n < 0) return -1;
        for (int i = 0; i < n; ++i) {
            /* Duplicate edge to same object: keep strongest record,
             * earliest on ties (insertion order). */
            int dominated = 0;
            for (int j = 0; j < n; ++j) {
                if (j == i || strcmp(edges[j].object, edges[i].object) != 0)
                    continue;
                if (edges[j].confidence > edges[i].confidence ||
                    (edges[j].confidence == edges[i].confidence && j < i)) {
                    dominated = 1;
                    break;
                }
            }
            if (dominated) continue;
            if (chain_hop_contested(edges[i].subject, predicate,
                                    edges[i].object)) continue;
            int seen = 0;
            for (int k = 0; k < node_count; ++k)
                if (strcmp(names[k], edges[i].object) == 0) seen = 1;
            if (seen) continue;
            if (node_count >= CHAIN_MAX_NODES) continue;
            int idx = node_count++;
            safe_strcpy(names[idx], edges[i].object, sizeof(names[idx]));
            parent[idx] = head;
            depth[idx] = depth[head] + 1;
            via_id[idx] = edges[i].id;
            via_conf[idx] = clamp_probability(edges[i].confidence);
            if (strcmp(edges[i].object, object) == 0) {
                found_at = idx;
                break;
            }
        }
    }
    if (found_at < 0) return 0; /* chain breaks: abstain untouched */

    int hops = depth[found_at];
    float strength = 1.0f;
    int path[REASONING_CHAIN_MAX_HOPS + 1];
    for (int idx = found_at, pos = hops; idx >= 0; idx = parent[idx])
        path[pos--] = idx;
    for (int h = 1; h <= hops; ++h) {
        strength *= via_conf[path[h]];
        out->premise_ids[h - 1] = via_id[path[h]];
    }
    for (int h = 1; h < hops; ++h) strength *= 0.9f;
    strength = clamp_probability(strength);

    int hyp = reasoning_add_hypothesis(r, claim, 0.5f);
    if (hyp < 0) return -1;
    char description[64];
    snprintf(description, sizeof(description),
             "chain:%d-hop %s provenance-in-answer", hops, predicate);
    if (reasoning_add_evidence_for_hypothesis(r, hyp, description,
                                              strength, true) < 0)
        return -1;

    out->found = 1;
    out->abstained = 0;
    out->hop_count = hops;
    out->strength = strength;
    for (int h = 0; h <= hops; ++h) safe_strcpy(out->nodes[h], names[path[h]],
                sizeof(out->nodes[h]));
    out->verified = (reasoning_verify_hypothesis(r, hyp) == 0) ? 1 : 0;
    if (out->verified) {
        if (reasoning_deduct(r, hyp) == 0)
            out->conclusion_index = r->adv_conclusion_count - 1;
    }
    return 0;
}

int reasoning_deduct(ReasoningState* r, int hypothesis_index) {
    if (!valid_counts(r) || hypothesis_index < 0 ||
        hypothesis_index >= r->hypothesis_count) return -1;
    if (reasoning_verify_hypothesis(r, hypothesis_index) != 0) return -1;

    ReasoningHypothesis* h = &r->hypotheses[hypothesis_index];
    int index = reasoning_add_adv_conclusion(r, h->claim,
                                              REASONING_DEDUCTIVE, h->confidence);
    if (index < 0) return -1;
    r->adv_conclusions[index].source_hypothesis = h;
    r->current_reasoning_mode = REASONING_DEDUCTIVE;
    ++r->total_reasonings;
    ++r->successful_reasonings;
    return 0;
}

int reasoning_induce(ReasoningState* r) {
    if (!valid_counts(r) || r->evidence_count < 2) return -1;

    for (int i = 0; i < r->hypothesis_count; ++i) {
        int supporting = 0;
        for (int j = 0; j < r->evidence_count; ++j) {
            if (r->evidence[j].hypothesis_index == i && r->evidence[j].supports == 1)
                ++supporting;
        }
        if (supporting < 2 || reasoning_verify_hypothesis(r, i) != 0) continue;

        ReasoningHypothesis* h = &r->hypotheses[i];
        int index = reasoning_add_adv_conclusion(r, h->claim,
                                                  REASONING_INDUCTIVE, h->confidence);
        if (index < 0) return -1;
        r->adv_conclusions[index].source_hypothesis = h;
        r->current_reasoning_mode = REASONING_INDUCTIVE;
        ++r->total_reasonings;
        ++r->successful_reasonings;
        return 0;
    }
    return -1;
}

/* These modes need explicit candidate sets/relations. The legacy functions
 * fabricated explanations or analogies from unrelated strings, so they now
 * fail closed until those inputs are represented in the data model. */
int reasoning_abduce(ReasoningState* r) {
    (void)r;
    return -1;
}

int reasoning_analogize(ReasoningState* r, int from_hypothesis) {
    (void)r;
    (void)from_hypothesis;
    return -1;
}

int reasoning_infer_causal(ReasoningState* r, int cause_idx, int effect_idx) {
    (void)r;
    (void)cause_idx;
    (void)effect_idx;
    return -1;
}

void reasoning_think(ReasoningState* r, const char* thought) {
    if (!r || !thought || thought[0] == '\0' ||
        r->thought_count < 0 || r->thought_count >= MAX_THOUGHTS) return;
    strncpy(r->thoughts[r->thought_count], thought,
            sizeof(r->thoughts[r->thought_count]) - 1);
    r->thoughts[r->thought_count][sizeof(r->thoughts[0]) - 1] = '\0';
    r->current_thought = r->thought_count++;
}

const char* reasoning_get(ReasoningState* r) {
    if (!r || r->thought_count <= 0 || r->thought_count > MAX_THOUGHTS ||
        r->current_thought < 0 || r->current_thought >= r->thought_count) return NULL;
    return r->thoughts[r->current_thought];
}

static ReasoningState state = {0};

ReasoningState* reasoning_module_state(void) {
    return &state;
}

Module* reasoning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "reasoning", &state, reasoning_init, reasoning_run, reasoning_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: NUL-terminated within
 * the field, zero-padded past the NUL; nonempty unless allowed. */
static int reasoning_text_field(const char* field, size_t size,
                         int allow_empty) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || (nul == field && !allow_empty)) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int reasoning_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReasoningHypothesisMsg)) {
        return -1;
    }
    ReasoningHypothesisMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ReasoningState* r = reasoning_module_state();
    if (!r || !reasoning_text_field(payload.claim,
                                    sizeof(payload.claim), 0) ||
        !isfinite(payload.confidence) || payload.confidence < 0.0f ||
        payload.confidence > 1.0f ||
        r->hypothesis_count < 0 ||
        r->hypothesis_count >= MAX_HYPOTHESES) {
        return -1;
    }
    return reasoning_add_hypothesis(r, payload.claim,
                                    payload.confidence) >= 0 ? 0 : -1;
}
