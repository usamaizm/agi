#include "../memory_consolidation.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static McEpisode ep(uint32_t id, const char* source, const char* text,
                    int sig, int recalls, int64_t ts) {
    McEpisode e;
    memset(&e, 0, sizeof(e));
    e.id = id;
    snprintf(e.source, sizeof(e.source), "%s", source);
    snprintf(e.text, sizeof(e.text), "%s", text);
    e.significance_milli = sig;
    e.recall_count = recalls;
    e.timestamp = ts;
    return e;
}

static McPolicy policy(void) {
    McPolicy p = {2, 2, 300, 800, 100, 100, 50};
    return p;
}

int main(void) {
    McPolicy pol = policy();
    static McReport r;

    /* Corroborated repetition consolidates, PROPOSED only. */
    McEpisode eps[] = {
        ep(1, "sensor", "Dock beacon is lit", 800, 0, 900),
        ep(2, "teach", "dock beacon is lit!", 800, 1, 950),
        ep(3, "sensor", "dock beacon is lit", 800, 0, 990),
    };
    CHECK(mc_consolidate(eps, 3, 1000, &pol, &r) == MC_OK);
    CHECK(r.input_count == 3 && r.cluster_count == 1);
    CHECK(r.candidate_count == 1 && r.candidate_member_count == 3);
    CHECK(r.forgotten_count == 0 && r.retained_count == 0);
    CHECK(r.protected_count == 3);
    CHECK(r.candidates[0].status == MC_CANDIDATE_PROPOSED);
    CHECK(r.candidates[0].distinct_sources == 2);
    CHECK(r.candidates[0].member_ids[0] == 1 &&
          r.candidates[0].member_ids[2] == 3);
    CHECK(r.candidates[0].first_seen == 900 &&
          r.candidates[0].last_seen == 990);
    CHECK(r.candidates[0].confidence_milli > 0 &&
          r.candidates[0].confidence_milli <= 950);

    /* Determinism: shuffled input, identical report. */
    McEpisode shuffled[] = {eps[2], eps[0], eps[1]};
    static McReport r2;
    CHECK(mc_consolidate(shuffled, 3, 1000, &pol, &r2) == MC_OK);
    CHECK(memcmp(&r, &r2, sizeof(r)) == 0);

    /* One source repeating itself is not corroboration. */
    McEpisode solo[] = {
        ep(1, "sensor", "gate is open", 900, 0, 990),
        ep(2, "sensor", "gate is open", 900, 0, 995),
        ep(3, "sensor", "gate is open", 900, 0, 999),
    };
    CHECK(mc_consolidate(solo, 3, 1000, &pol, &r) == MC_OK);
    CHECK(r.candidate_count == 0 && r.retained_count == 3);

    /* Near-duplicates cluster; dissimilar text does not. */
    McEpisode near[] = {
        ep(1, "a", "the quick brown fox jumps", 800, 0, 990),
        ep(2, "b", "quick brown fox jumps", 800, 0, 995),
        ep(3, "c", "completely different words here now", 800, 0, 999),
    };
    McPolicy loose = pol; loose.similarity_milli = 700;
    CHECK(mc_consolidate(near, 3, 1000, &loose, &r) == MC_OK);
    CHECK(r.cluster_count == 2 && r.candidate_count == 1);
    CHECK(r.retained_count == 1);
    CHECK(r.input_count == r.candidate_member_count +
          r.forgotten_count + r.retained_count);

    /* Forgetting tombstones decayed unrecalled episodes only;
     * recalled and young episodes are retained. */
    McEpisode old[] = {
        ep(1, "a", "faded thing", 800, 0, 0),      /* decayed, forgotten */
        ep(2, "b", "recalled thing", 800, 2, 0),   /* boost + recall: kept */
        ep(3, "c", "young thing", 50, 0, 990),     /* too young to forget */
    };
    CHECK(mc_consolidate(old, 3, 1000, &pol, &r) == MC_OK);
    CHECK(r.forgotten_count == 1 && r.tombstones[0].episode_id == 1);
    CHECK(strcmp(r.tombstones[0].reason, "decayed-unrecalled") == 0);
    CHECK(r.tombstones[0].forgotten_at == 1000);
    CHECK(r.retained_count == 2);

    /* Consolidated members are protected even when decayed. */
    McEpisode prot[] = {
        ep(1, "a", "old shared fact", 400, 0, 0),
        ep(2, "b", "old shared fact", 400, 0, 0),
    };
    McPolicy low = pol; low.min_mean_significance_milli = 0;
    CHECK(mc_consolidate(prot, 2, 1000, &low, &r) == MC_OK);
    CHECK(r.candidate_count == 1 && r.forgotten_count == 0);
    CHECK(r.protected_count == 2);

    /* Effective significance: exact half-life decay + recall boost. */
    int eff = -1;
    McEpisode e1 = ep(1, "a", "x", 800, 0, 900);
    CHECK(mc_effective_significance(&e1, 1000, 100, &eff) == MC_OK && eff == 400);
    McEpisode e2 = ep(1, "a", "x", 800, 10, 1000);
    CHECK(mc_effective_significance(&e2, 1000, 100, &eff) == MC_OK && eff == 1000);
    McEpisode e3 = ep(1, "a", "x", 800, 1, 1000);
    CHECK(mc_effective_significance(&e3, 1000, 100, &eff) == MC_OK && eff == 850);

    /* Deterministic replay: strongest wins, ties to lowest id. */
    uint32_t pick = 0;
    McEpisode replay[] = {
        ep(5, "a", "same strength", 500, 0, 1000),
        ep(2, "b", "same strength", 500, 0, 1000),
        ep(9, "c", "weaker", 100, 0, 1000),
    };
    CHECK(mc_replay_pick(replay, 3, 1000, 100, &pick) == MC_OK && pick == 2);
    pick = 77;
    CHECK(mc_replay_pick(replay, 0, 1000, 100, &pick) == MC_ERR_INVALID);
    CHECK(pick == 77);

    /* Fail closed, output untouched: duplicate id, future episode,
     * bad policy, tokenless text, out-of-range significance. */
    memset(&r, 0xA5, sizeof(r));
    static McReport before;
    memcpy(&before, &r, sizeof(r));
    McEpisode dup[] = {ep(1, "a", "one", 500, 0, 0), ep(1, "b", "two", 500, 0, 0)};
    CHECK(mc_consolidate(dup, 2, 1000, &pol, &r) == MC_ERR_INVALID);
    McEpisode future[] = {ep(1, "a", "one", 500, 0, 1001)};
    CHECK(mc_consolidate(future, 1, 1000, &pol, &r) == MC_ERR_INVALID);
    McPolicy bad = pol; bad.min_support = 1;
    CHECK(mc_consolidate(eps, 3, 1000, &bad, &r) == MC_ERR_INVALID);
    McEpisode punct[] = {ep(1, "a", "!!!", 500, 0, 0)};
    CHECK(mc_consolidate(punct, 1, 1000, &pol, &r) == MC_ERR_INVALID);
    McEpisode range[] = {ep(1, "a", "one", 1001, 0, 0)};
    CHECK(mc_consolidate(range, 1, 1000, &pol, &r) == MC_ERR_INVALID);
    CHECK(memcmp(&r, &before, sizeof(r)) == 0);

    /* Empty input is a valid empty pass. */
    CHECK(mc_consolidate(NULL, 0, 1000, &pol, &r) == MC_OK);
    CHECK(r.input_count == 0 && r.candidate_count == 0);

    if (failures == 0) printf("test_memory_consolidation: OK\n");
    return failures ? 1 : 0;
}
