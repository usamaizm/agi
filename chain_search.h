#ifndef CHAIN_SEARCH_H
#define CHAIN_SEARCH_H

/*
 * chain_search.h — verifier-guided chain search (frontier slice 1).
 *
 * reasoning_consult_chain returns the single shortest chain. This
 * substrate searches instead: a bounded beam over partial chains,
 * each hop scored by a process score (assertion confidence x
 * source-calibration factor), partial chains ranked by product of
 * hop scores with the same 0.9^(hops-1) decay the transitive
 * closure uses, and a budget governor that caps expansions and
 * scales the cap by caller-reported difficulty (impasses and
 * conflict records). Abstaining after search is counted separately
 * from abstaining after one lookup: it is stronger evidence that
 * no chain exists in the accepted graph.
 *
 * Epistemics are unchanged and fail-closed: hops are ACCEPTED
 * assertions only, for the transitive predicates is_a and causes;
 * a hop with a disputed exact twin or an accepted/disputed negated
 * twin is unusable; PROPOSED/DISPUTED/RETRACTED assertions are
 * never hops. Search finds better chains over existing knowledge;
 * it creates no knowledge and promotes nothing. Nothing is written
 * to the assertion store.
 *
 * Source calibration is injected as a callback so this substrate
 * does not own the calibration ledger: the callback returns a
 * Brier score in [0,1] for a source id, or a negative value when
 * the source has no calibration record (neutral factor). The hop
 * factor is (1 - brier), clamped to [0.05, 1].
 */

#include <stdint.h>

#define CHAIN_SEARCH_MAX_HOPS 8
#define CHAIN_SEARCH_MAX_BEAM 16
#define CHAIN_SEARCH_MAX_EXPANSIONS 512

typedef float (*ChainSearchBrierFn)(const char* source_id, void* ctx);

typedef struct {
    int beam_width;      /* 1..CHAIN_SEARCH_MAX_BEAM */
    int max_hops;        /* 1..CHAIN_SEARCH_MAX_HOPS */
    int max_expansions;  /* hard cap, 1..CHAIN_SEARCH_MAX_EXPANSIONS */
    int impasse_count;   /* difficulty signal, >= 0 */
    int conflict_count;  /* difficulty signal, >= 0 */
    float verify_threshold; /* strength needed for verified, (0,1] */
    ChainSearchBrierFn brier_for_source; /* may be NULL: neutral */
    void* brier_ctx;
} ChainSearchConfig;

typedef struct {
    int found;                 /* a complete chain was selected */
    int verified;              /* strength met verify_threshold */
    int abstained_after_search;/* searched, no complete chain */
    int budget_exhausted;      /* governor stopped the search */
    int hop_count;
    uint64_t premise_ids[CHAIN_SEARCH_MAX_HOPS];
    char nodes[CHAIN_SEARCH_MAX_HOPS + 1][64];
    float hop_scores[CHAIN_SEARCH_MAX_HOPS]; /* per-hop process score */
    float strength;            /* product of hop scores x decay */
    int expansions_used;
    int expansions_budget;     /* governor-granted budget */
    int pruned;                /* partial chains cut by the beam */
    int contested_skipped;     /* hops rejected as contested */
} ChainSearchResult;

/* Difficulty-adaptive budget: base quarter of the cap, plus an
 * eighth per impasse and per conflict record, never above the cap
 * and never below 1. Pure function of the config; exposed so the
 * governor's arithmetic is directly testable. Returns -1 on bad
 * config. */
int chain_search_budget(const ChainSearchConfig* cfg);

/* Beam search subject -> ... -> object. Returns 0 when the search
 * was performed (found or abstained_after_search), -1 on bad input
 * (out untouched on -1 except when out itself is the bad input). */
int chain_search_run(const char* subject, const char* predicate,
                     const char* object, const ChainSearchConfig* cfg,
                     ChainSearchResult* out);

#endif
