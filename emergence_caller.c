#include "emergence_caller.h"

#include "memory_safety.h"
#include "sha256.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int per_mille(int v) { return v >= 0 && v <= 1000; }

static int valid_seed(const EmergenceRsiSeed* seed) {
    size_t i;
    if (!seed) return 0;
    if (seed->status != EMERGENCE_RSI_SEED_CANDIDATE_ONLY) return 0;
    /* Gate flags are constants of the record, not options. */
    if (seed->requires_sandbox != 1 || seed->requires_heldout != 1 ||
        seed->promotes != 0 || seed->knowledge_accepted != 0) {
        return 0;
    }
    if (seed->suggested_target[0] == '\0' ||
        strlen(seed->suggested_target) >= RSI_LOOP_TARGET_MAX) {
        return 0;
    }
    if (!per_mille(seed->crossover_density_per_mille) ||
        !per_mille(seed->giant_fraction_per_mille) ||
        !per_mille(seed->continuous_score_per_mille) ||
        !per_mille(seed->continuous_delta_per_mille) ||
        !per_mille(seed->null_giant_fraction_per_mille) ||
        !per_mille(seed->null_continuous_score_per_mille)) {
        return 0;
    }
    if (seed->threshold_twin_score_per_mille != 0 &&
        seed->threshold_twin_score_per_mille != 1000) {
        return 0;
    }
    /* Margin arithmetic must be exact, and a candidate beat its
     * shuffled null, so the margin is never negative. */
    if (seed->null_margin_per_mille !=
            seed->continuous_score_per_mille -
                seed->null_continuous_score_per_mille ||
        seed->null_margin_per_mille < 0) {
        return 0;
    }
    if (seed->member_count < 2 ||
        seed->member_count > EMERGENCE_RSI_MAX_NODES) {
        return 0;
    }
    for (i = 0; i < seed->member_count; i++) {
        if (seed->member_ids[i] <= 0) return 0;
        if (i > 0 && seed->member_ids[i] <= seed->member_ids[i - 1]) {
            return 0; /* canonical id order, no duplicates */
        }
    }
    return 1;
}

static int valid_bar(const RsiBar* bar) {
    return bar && isfinite(bar->min_gain) && bar->min_gain >= 0.0 &&
           bar->max_regressions >= 0 && bar->min_heldout_samples > 0 &&
           bar->require_sandbox_pass == 1;
}

static int valid_caller(const EmergenceCaller* caller) {
    return caller && caller->budget_total >= 1 &&
           caller->budget_total <= EMERGENCE_CALLER_MAX_BUDGET &&
           caller->budget_used >= 0 &&
           caller->budget_used <= caller->budget_total;
}

int emergence_caller_init(EmergenceCaller* caller, int budget) {
    if (!caller || budget < 1 || budget > EMERGENCE_CALLER_MAX_BUDGET) {
        return EMERGENCE_CALLER_ERR_INVALID;
    }
    memset(caller, 0, sizeof(*caller));
    caller->budget_total = budget;
    return EMERGENCE_CALLER_OK;
}

int emergence_caller_seed_digest(const EmergenceRsiSeed* seed,
                                 char out[EMERGENCE_CALLER_DIGEST_HEX]) {
    /* Canonical encoding v1: fixed field order, decimal integers,
     * member ids comma-separated in canonical (increasing) order.
     * Sized for the worst case: 128 ids of up to 10 digits. */
    char buf[2048];
    unsigned char digest[SHA256_DIGEST_LEN];
    int n;
    size_t i;
    int j;
    if (!out || !valid_seed(seed)) return EMERGENCE_CALLER_ERR_INVALID;
    n = snprintf(buf, sizeof(buf),
                 "emergence-rsi-seed-v1\n"
                 "target=%s\n"
                 "crossover=%d\n"
                 "giant=%d\n"
                 "continuous=%d\n"
                 "delta=%d\n"
                 "twin=%d\n"
                 "null_giant=%d\n"
                 "null_continuous=%d\n"
                 "margin=%d\n"
                 "members=",
                 seed->suggested_target,
                 seed->crossover_density_per_mille,
                 seed->giant_fraction_per_mille,
                 seed->continuous_score_per_mille,
                 seed->continuous_delta_per_mille,
                 seed->threshold_twin_score_per_mille,
                 seed->null_giant_fraction_per_mille,
                 seed->null_continuous_score_per_mille,
                 seed->null_margin_per_mille);
    if (n < 0 || (size_t)n >= sizeof(buf)) {
        return EMERGENCE_CALLER_ERR_INVALID;
    }
    for (i = 0; i < seed->member_count; i++) {
        int m = snprintf(buf + n, sizeof(buf) - (size_t)n, "%s%d",
                         i == 0 ? "" : ",", seed->member_ids[i]);
        if (m < 0 || (size_t)m >= sizeof(buf) - (size_t)n) {
            return EMERGENCE_CALLER_ERR_INVALID;
        }
        n += m;
    }
    if ((size_t)n + 2 > sizeof(buf)) return EMERGENCE_CALLER_ERR_INVALID;
    buf[n++] = '\n';
    buf[n] = '\0';
    sha256((const unsigned char*)buf, (size_t)n, digest);
    for (j = 0; j < (int)SHA256_DIGEST_LEN; j++) {
        snprintf(out + j * 2, 3, "%02x", digest[j]);
    }
    out[64] = '\0';
    return EMERGENCE_CALLER_OK;
}

int emergence_caller_seed_proposal(EmergenceCaller* caller, RsiLoop* loop,
                                   int parent_id,
                                   const EmergenceRsiSeed* seed,
                                   const RsiBar* bar,
                                   EmergenceCallerResult* out) {
    char digest[EMERGENCE_CALLER_DIGEST_HEX];
    int id;
    int i;
    if (!valid_caller(caller) || !loop || !out || parent_id < 0) {
        if (valid_caller(caller)) caller->rejected_invalid++;
        return EMERGENCE_CALLER_ERR_INVALID;
    }
    if (seed && seed->status == EMERGENCE_RSI_SEED_NONE) {
        caller->rejected_no_candidate++;
        return EMERGENCE_CALLER_ERR_NO_CANDIDATE;
    }
    if (!valid_seed(seed) || !valid_bar(bar)) {
        caller->rejected_invalid++;
        return EMERGENCE_CALLER_ERR_INVALID;
    }
    if (emergence_caller_seed_digest(seed, digest) !=
        EMERGENCE_CALLER_OK) {
        caller->rejected_invalid++;
        return EMERGENCE_CALLER_ERR_INVALID;
    }
    /* Duplicate check before budget: re-seeding the same bundle is
     * refused without spending budget. */
    for (i = 0; i < loop->proposal_count; i++) {
        if (strcmp(loop->proposals[i].candidate_digest, digest) == 0) {
            caller->rejected_duplicate++;
            return EMERGENCE_CALLER_ERR_DUPLICATE;
        }
    }
    if (caller->budget_used >= caller->budget_total) {
        caller->rejected_budget++;
        return EMERGENCE_CALLER_ERR_BUDGET;
    }
    id = rsi_loop_propose(loop, parent_id, seed->suggested_target,
                          digest, bar);
    if (id < 0) {
        caller->rejected_loop++;
        return EMERGENCE_CALLER_ERR_LOOP;
    }
    caller->budget_used++;
    caller->seeded++;
    caller->last_proposal_id = id;
    safe_strcpy(caller->last_digest, digest, sizeof(caller->last_digest));
    memset(out, 0, sizeof(*out));
    out->proposal_id = id;
    safe_strcpy(out->candidate_digest, digest, sizeof(out->candidate_digest));
    safe_strcpy(out->target, seed->suggested_target, sizeof(out->target));
    out->member_count = seed->member_count;
    out->budget_remaining = caller->budget_total - caller->budget_used;
    out->requires_sandbox = 1;
    out->requires_heldout = 1;
    out->promotes = 0;
    out->knowledge_accepted = 0;
    return EMERGENCE_CALLER_OK;
}

int emergence_caller_budget_remaining(const EmergenceCaller* caller) {
    if (!valid_caller(caller)) return -1;
    return caller->budget_total - caller->budget_used;
}
