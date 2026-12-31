#include "lane_ledger.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_successor(const char *id, const char *want)
{
    char out[LANE_LEDGER_ID_BUF];
    assert(lane_id_successor(id, out, sizeof(out)) == 0);
    assert(strcmp(out, want) == 0);
}

int main(void)
{
    LaneLedger ledger;
    LaneLedger other;
    LaneEntry entry;
    uint64_t size = 0;
    uint64_t index = 0;
    int tier = 0;
    int cmp = 0;
    char out[LANE_LEDGER_ID_BUF];
    int i;

    /* ID validity: canonical forms only. */
    assert(lane_id_valid("A1") && lane_id_valid("Z1"));
    assert(lane_id_valid("AA") && lane_id_valid("ZZ"));
    assert(lane_id_valid("AAA") && lane_id_valid("ZZZ"));
    assert(lane_id_valid("AAAA") && lane_id_valid("ZZZZZZZZ"));
    assert(!lane_id_valid("A"));
    assert(!lane_id_valid("A2"));
    assert(!lane_id_valid("AA1"));
    assert(!lane_id_valid("a1"));
    assert(!lane_id_valid("Aa"));
    assert(!lane_id_valid(""));
    assert(!lane_id_valid(NULL));
    assert(!lane_id_valid("ZZZZZZZZZ")); /* past the width bound */

    assert(lane_id_tier("Z1", &tier) == 0 && tier == 1);
    assert(lane_id_tier("AZ", &tier) == 0 && tier == 2);
    assert(lane_id_tier("AAA", &tier) == 0 && tier == 3);
    assert(lane_id_tier("AAAA", &tier) == 0 && tier == 4);
    assert(lane_id_tier("nope", &tier) == -1);

    /* Successor carries across tiers; AZ and ZZ are not endings. */
    expect_successor("A1", "B1");
    expect_successor("Y1", "Z1");
    expect_successor("Z1", "AA");
    expect_successor("AA", "AB");
    expect_successor("AZ", "BA");
    expect_successor("ZZ", "AAA");
    expect_successor("AAZ", "ABA");
    expect_successor("ZZZ", "AAAA");
    strcpy(out, "untouched");
    assert(lane_id_successor("ZZZZZZZZ", out, sizeof(out)) == -1);
    assert(strcmp(out, "untouched") == 0); /* fail-closed, no wrap */
    assert(lane_id_successor("AAA", out, 3) == -1); /* too small */

    /* Ordering is tier first, then lexicographic. */
    assert(lane_id_compare("Z1", "AA", &cmp) == 0 && cmp < 0);
    assert(lane_id_compare("AZ", "BA", &cmp) == 0 && cmp < 0);
    assert(lane_id_compare("ZZ", "AAA", &cmp) == 0 && cmp < 0);
    assert(lane_id_compare("ZZZ", "AAAA", &cmp) == 0 && cmp < 0);
    assert(lane_id_compare("AAA", "AAA", &cmp) == 0 && cmp == 0);
    assert(lane_id_compare("AAA", "bad", &cmp) == -1);

    assert(lane_tier_size(1, &size) == 0 && size == 26);
    assert(lane_tier_size(2, &size) == 0 && size == 676);
    assert(lane_tier_size(3, &size) == 0 && size == 17576);
    assert(lane_tier_size(0, &size) == -1);
    assert(lane_tier_size(9, &size) == -1);
    assert(lane_id_index("A1", &index) == 0 && index == 0);
    assert(lane_id_index("Z1", &index) == 0 && index == 25);
    assert(lane_id_index("AA", &index) == 0 && index == 0);
    assert(lane_id_index("AZ", &index) == 0 && index == 25);
    assert(lane_id_index("BA", &index) == 0 && index == 26);
    assert(lane_id_index("ZZZ", &index) == 0 && index == 17575);

    /* A full tier-1 walk visits exactly 26 lanes then carries. */
    strcpy(out, "A1");
    for (i = 0; i < 26; i++) {
        char next[LANE_LEDGER_ID_BUF];
        assert(lane_id_successor(out, next, sizeof(next)) == 0);
        strcpy(out, next);
    }
    assert(strcmp(out, "AA") == 0);

    /* Registration rules. */
    lane_ledger_init(&ledger);
    assert(lane_ledger_register(&ledger, "AAA", "lane ledger",
                                LANE_RUNNING, NULL) == 0);
    assert(lane_ledger_register(&ledger, "AAA", "duplicate",
                                LANE_MISSING, NULL) == -1);
    assert(lane_ledger_register(&ledger, "AAB", "declared done",
                                LANE_DONE, "evidence") == -1);
    assert(lane_ledger_register(&ledger, "AAB", "staged no evidence",
                                LANE_STAGED, NULL) == -1);
    assert(lane_ledger_register(&ledger, "AAB", "",
                                LANE_MISSING, NULL) == -1);
    assert(lane_ledger_register(&ledger, "bad", "topic",
                                LANE_MISSING, NULL) == -1);
    assert(lane_ledger_register(&ledger, "AJ", "D3 implementation",
                                LANE_BLOCKED_OWNER, NULL) == 0);
    assert(lane_ledger_register(&ledger, "ZZ", "tier two end",
                                LANE_MISSING, NULL) == 0);
    assert(ledger.lane_count == 3);
    assert(ledger.history_count == 3);
    assert(ledger.history[0].seq == 1 && ledger.history[2].seq == 3);

    /* Blocked-owner cannot jump to DONE, with or without a ruling,
     * and cannot leave at all without one. */
    assert(lane_ledger_transition(&ledger, "AJ", LANE_DONE,
                                  "evidence", 1) == -1);
    assert(lane_ledger_transition(&ledger, "AJ", LANE_RUNNING,
                                  NULL, 0) == -1);
    assert(lane_ledger_find(&ledger, "AJ", &entry) == 0);
    assert(entry.status == LANE_BLOCKED_OWNER); /* untouched */
    assert(lane_ledger_transition(&ledger, "AJ", LANE_RUNNING,
                                  NULL, 1) == 0);
    assert(ledger.history[ledger.history_count - 1]
               .owner_ruling_recorded == 1);

    /* STAGED/DONE need evidence; DONE is terminal. */
    assert(lane_ledger_transition(&ledger, "AAA", LANE_DONE,
                                  "evidence", 0) == -1);
    assert(lane_ledger_transition(&ledger, "AAA", LANE_STAGED,
                                  NULL, 0) == -1);
    assert(lane_ledger_transition(&ledger, "AAA", LANE_STAGED,
                                  "MANIFEST aaa-1", 0) == 0);
    assert(lane_ledger_transition(&ledger, "AAA", LANE_DONE,
                                  "merged 8/8 green", 0) == 0);
    assert(lane_ledger_transition(&ledger, "AAA", LANE_RUNNING,
                                  NULL, 0) == -1);
    assert(lane_ledger_transition(&ledger, "QQ", LANE_RUNNING,
                                  NULL, 0) == -1);
    assert(lane_ledger_transition(&ledger, "ZZ", LANE_STAGED,
                                  "skip running", 0) == -1);

    /* Counts and next-open skip DONE and BLOCKED-OWNER. */
    assert(lane_ledger_count_status(&ledger, LANE_DONE) == 1);
    assert(lane_ledger_count_status(&ledger, LANE_RUNNING) == 1);
    assert(lane_ledger_count_status(&ledger, LANE_MISSING) == 1);
    assert(lane_ledger_next_open(&ledger, &entry) == 0);
    assert(strcmp(entry.id, "AJ") == 0); /* tier 2 before ZZ, AAA done */

    /* Tier completeness is never claimable unenumerated. */
    assert(lane_ledger_tier_complete(&ledger, 1) == 0);
    assert(lane_ledger_tier_complete(&ledger, 3) == 0);
    lane_ledger_init(&other);
    {
        char id[LANE_LEDGER_ID_BUF] = "A1";
        for (i = 0; i < 26; i++) {
            char next[LANE_LEDGER_ID_BUF];
            assert(lane_ledger_register(&other, id, "tier one",
                                        LANE_RUNNING, NULL) == 0);
            assert(lane_ledger_transition(&other, id, LANE_STAGED,
                                          "evidence", 0) == 0);
            assert(lane_ledger_transition(&other, id, LANE_DONE,
                                          "evidence", 0) == 0);
            assert(lane_id_successor(id, next, sizeof(next)) == 0);
            strcpy(id, next);
        }
        assert(strcmp(id, "AA") == 0);
    }
    assert(lane_ledger_tier_complete(&other, 1) == 1);
    assert(lane_ledger_tier_complete(&other, 2) == 0);
    assert(lane_ledger_next_open(&other, &entry) == -1);

    /* Digest is insertion-order independent, status sensitive. */
    lane_ledger_init(&other);
    assert(lane_ledger_register(&other, "ZZ", "tier two end",
                                LANE_MISSING, NULL) == 0);
    assert(lane_ledger_register(&other, "AJ", "D3 implementation",
                                LANE_RUNNING, NULL) == 0);
    assert(lane_ledger_register(&other, "AAA", "lane ledger",
                                LANE_RUNNING, NULL) == 0);
    assert(lane_ledger_transition(&other, "AAA", LANE_STAGED,
                                  "MANIFEST aaa-1", 0) == 0);
    assert(lane_ledger_transition(&other, "AAA", LANE_DONE,
                                  "merged 8/8 green", 0) == 0);
    assert(lane_ledger_digest(&other) == lane_ledger_digest(&ledger));
    assert(lane_ledger_transition(&other, "ZZ", LANE_RUNNING,
                                  NULL, 0) == 0);
    assert(lane_ledger_digest(&other) != lane_ledger_digest(&ledger));

    assert(strcmp(lane_status_name(LANE_BLOCKED_OWNER),
                  "BLOCKED-OWNER") == 0);
    assert(strcmp(lane_status_name(LANE_STATUS_COUNT), "INVALID") == 0);

    printf("test_lane_ledger: OK\n");
    return 0;
}
