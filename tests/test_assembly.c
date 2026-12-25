#include "assembly.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, msg)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            printf("FAIL: %s (line %d)\n", msg, __LINE__); \
            failures++;                                   \
        }                                                 \
    } while (0)

static AssemblyBond bond_of(Assembly* a, const char* x, const char* y) {
    AssemblyBond bond;
    memset(&bond, 0, sizeof(bond));
    if (assembly_bond(a, x, y, &bond) != ASSEMBLY_OK) bond.strength = -1;
    return bond;
}

int main(void) {
    static Assembly a;
    AssemblyStats stats;
    AssemblyBond bond;
    AssemblyDissolution rec;

    CHECK(assembly_init(NULL) == ASSEMBLY_ERR_INVALID, "init null");
    CHECK(assembly_init(&a) == ASSEMBLY_OK, "init");
    CHECK(assembly_add_node(&a, "kernel", true) == ASSEMBLY_OK, "seed node");
    CHECK(assembly_add_node(&a, "router", true) == ASSEMBLY_OK, "seed 2");
    CHECK(assembly_add_node(&a, "cognition", false) == ASSEMBLY_OK, "node");
    CHECK(assembly_add_node(&a, "memory", false) == ASSEMBLY_OK, "node 2");
    CHECK(assembly_add_node(&a, "wrong", false) == ASSEMBLY_OK, "wrong node");
    CHECK(assembly_add_node(&a, "kernel", false) == ASSEMBLY_ERR_DUPLICATE,
          "duplicate node");
    CHECK(assembly_add_node(&a, "", false) == ASSEMBLY_ERR_INVALID,
          "empty name");

    /* Reject matrix: state untouched. */
    CHECK(assembly_propose(&a, "kernel", "ghost",
                           ASSEMBLY_EVIDENCE_DESCRIPTOR, 1) ==
              ASSEMBLY_ERR_NOT_FOUND,
          "unknown node");
    CHECK(assembly_propose(&a, "kernel", "kernel",
                           ASSEMBLY_EVIDENCE_DESCRIPTOR, 1) ==
              ASSEMBLY_ERR_INVALID,
          "self bond");
    CHECK(assembly_propose(&a, "kernel", "cognition",
                           ASSEMBLY_EVIDENCE_EXCHANGE, 1) ==
              ASSEMBLY_ERR_EVIDENCE,
          "exchange cannot conjure bond");
    CHECK(assembly_propose(&a, "kernel", "cognition",
                           ASSEMBLY_EVIDENCE_SEED, 1) ==
              ASSEMBLY_ERR_EVIDENCE,
          "seed cannot conjure bond");
    assembly_stats(&a, &stats);
    CHECK(stats.formed == 0 && stats.provisional == 0, "rejects untouched");

    /* Provisional: one class, no authority, seed bonus only. */
    CHECK(assembly_propose(&a, "cognition", "kernel",
                           ASSEMBLY_EVIDENCE_DESCRIPTOR, 2) == ASSEMBLY_OK,
          "propose");
    bond = bond_of(&a, "kernel", "cognition"); /* reversed order resolves */
    CHECK(bond.state == ASSEMBLY_BOND_PROVISIONAL, "provisional");
    CHECK(bond.strength == 150, "seed bonus strength");
    CHECK(!assembly_bond_authoritative(&a, "kernel", "cognition"),
          "provisional no authority");
    CHECK(assembly_propose(&a, "kernel", "cognition",
                           ASSEMBLY_EVIDENCE_CAPABILITY, 3) ==
              ASSEMBLY_ERR_DUPLICATE,
          "duplicate bond either order");

    /* Repeating the same class never reaches tau. */
    CHECK(assembly_corroborate(&a, "kernel", "cognition",
                               ASSEMBLY_EVIDENCE_DESCRIPTOR, 4) ==
              ASSEMBLY_OK,
          "repeat class");
    bond = bond_of(&a, "kernel", "cognition");
    CHECK(bond.state == ASSEMBLY_BOND_PROVISIONAL,
          "one class never stabilizes");
    CHECK(bond.strength == 150, "repeat class no strength gain");

    /* Second independent class -> STABLE (tau=2). */
    CHECK(assembly_corroborate(&a, "kernel", "cognition",
                               ASSEMBLY_EVIDENCE_CAPABILITY, 5) ==
              ASSEMBLY_OK,
          "second class");
    bond = bond_of(&a, "kernel", "cognition");
    CHECK(bond.state == ASSEMBLY_BOND_STABLE, "tau2 stable");
    CHECK(bond.strength == 300, "new class strength");
    CHECK(assembly_bond_authoritative(&a, "cognition", "kernel"),
          "stable authoritative");

    /* Seed claim without a seed endpoint is unsubstantiated. */
    CHECK(assembly_propose(&a, "cognition", "memory",
                           ASSEMBLY_EVIDENCE_DESCRIPTOR, 6) == ASSEMBLY_OK,
          "unseeded propose");
    CHECK(assembly_corroborate(&a, "cognition", "memory",
                               ASSEMBLY_EVIDENCE_SEED, 7) ==
              ASSEMBLY_ERR_EVIDENCE,
          "seed claim rejected");
    bond = bond_of(&a, "cognition", "memory");
    CHECK(bond.state == ASSEMBLY_BOND_PROVISIONAL && bond.strength == 100,
          "unseeded cluster stays provisional, no bonus");

    /* Successful exchange is the second class for the unseeded bond. */
    CHECK(assembly_record_exchange(&a, "memory", "cognition", true, 8) ==
              ASSEMBLY_OK,
          "exchange success");
    bond = bond_of(&a, "cognition", "memory");
    CHECK(bond.state == ASSEMBLY_BOND_STABLE, "descriptor+exchange stable");
    CHECK(bond.successes == 1, "success counted");

    /* Kinetic trap: wrong node, descriptor only, failures dissolve
     * it fast; it never stabilizes. */
    CHECK(assembly_propose(&a, "router", "wrong",
                           ASSEMBLY_EVIDENCE_DESCRIPTOR, 9) == ASSEMBLY_OK,
          "wrong propose");
    CHECK(assembly_record_exchange(&a, "router", "wrong", false, 10) ==
              ASSEMBLY_OK,
          "wrong fail 1");
    bond = bond_of(&a, "router", "wrong");
    CHECK(bond.state == ASSEMBLY_BOND_PROVISIONAL, "wrong never stable");
    CHECK(assembly_record_exchange(&a, "router", "wrong", false, 11) ==
              ASSEMBLY_OK,
          "wrong fail 2");
    CHECK(assembly_record_exchange(&a, "router", "wrong", false, 12) ==
              ASSEMBLY_OK,
          "wrong fail 3 dissolves");
    CHECK(assembly_bond(&a, "router", "wrong", &bond) ==
              ASSEMBLY_ERR_NOT_FOUND,
          "wrong dissolved");
    CHECK(assembly_dissolution(&a, 0, &rec) == ASSEMBLY_OK, "dissolution rec");
    CHECK(rec.reason == ASSEMBLY_DISSOLVE_FAILURE && rec.tick == 12,
          "dissolution reason/tick");
    CHECK(strcmp(rec.a, "router") == 0 && strcmp(rec.b, "wrong") == 0,
          "dissolution pair canonical");

    /* Hysteresis: STABLE bond survives failures that would kill a
     * provisional one, weakens, then dissolves only sustained. */
    for (int i = 0; i < 5; i++) {
        CHECK(assembly_record_exchange(&a, "kernel", "cognition", false,
                                       13 + (uint64_t)i) == ASSEMBLY_OK,
              "stable failure");
    }
    bond = bond_of(&a, "kernel", "cognition");
    CHECK(bond.strength == 175, "stable weakened by 5x25");
    CHECK(bond.state == ASSEMBLY_BOND_WEAKENING, "weakening state");
    CHECK(!assembly_bond_authoritative(&a, "kernel", "cognition"),
          "weakening loses authority");
    /* Fresh success restores stability (strength back over bar:
     * exchange class already absent, so +150 then diminishing). */
    for (int i = 0; i < 5; i++) {
        CHECK(assembly_record_exchange(&a, "kernel", "cognition", true,
                                       18 + (uint64_t)i) == ASSEMBLY_OK,
              "recovery success");
    }
    bond = bond_of(&a, "kernel", "cognition");
    CHECK(bond.state == ASSEMBLY_BOND_STABLE, "recovered stable");

    /* Sustained failure eventually dissolves a stable bond. */
    for (int i = 0; i < 20; i++) {
        if (assembly_bond(&a, "kernel", "cognition", &bond) != ASSEMBLY_OK)
            break;
        CHECK(assembly_record_exchange(&a, "kernel", "cognition", false,
                                       23 + (uint64_t)i) == ASSEMBLY_OK,
              "sustained failure");
    }
    CHECK(assembly_bond(&a, "kernel", "cognition", &bond) ==
              ASSEMBLY_ERR_NOT_FOUND,
          "stable dissolved under sustained failure");

    /* Tick regression rejected, state untouched. */
    bond = bond_of(&a, "cognition", "memory");
    int before = bond.strength;
    CHECK(assembly_record_exchange(&a, "cognition", "memory", true, 1) ==
              ASSEMBLY_ERR_TICK,
          "tick regression");
    CHECK(bond_of(&a, "cognition", "memory").strength == before,
          "tick reject untouched");

    /* Annealing: stale unseeded bond weakens full rate and finally
     * dissolves as STALE; fresh evidence prevents it. */
    CHECK(assembly_anneal(&a, 100, 10) == 1, "anneal weakens stale");
    bond = bond_of(&a, "cognition", "memory");
    CHECK(bond.strength < before, "annealed weaker");
    CHECK(assembly_record_exchange(&a, "cognition", "memory", true, 101) ==
              ASSEMBLY_OK,
          "fresh evidence");
    CHECK(assembly_anneal(&a, 105, 10) == 0, "fresh bond not annealed");
    int guard = 0;
    while (assembly_bond(&a, "cognition", "memory", &bond) == ASSEMBLY_OK &&
           guard++ < 100) {
        assembly_anneal(&a, 200 + (uint64_t)guard * 20, 10);
    }
    CHECK(assembly_bond(&a, "cognition", "memory", &bond) ==
              ASSEMBLY_ERR_NOT_FOUND,
          "stale bond dissolved by annealing");
    assembly_stats(&a, &stats);
    CHECK(stats.dissolved_stale == 1, "stale dissolution counted");
    CHECK(stats.dissolved_failure == 2, "failure dissolutions counted");
    CHECK(stats.formed == 3, "formed exact");
    CHECK(stats.stable == 0 && stats.yield_per_mille == 0,
          "yield zero when nothing stable");

    /* Yield arithmetic exact: 2 formed, 1 good stable, 1 provisional
     * -> 500 per mille. */
    static Assembly b;
    CHECK(assembly_init(&b) == ASSEMBLY_OK, "init b");
    assembly_add_node(&b, "seed", true);
    assembly_add_node(&b, "x", false);
    assembly_add_node(&b, "y", false);
    assembly_propose(&b, "seed", "x", ASSEMBLY_EVIDENCE_DESCRIPTOR, 1);
    assembly_corroborate(&b, "seed", "x", ASSEMBLY_EVIDENCE_SEED, 2);
    assembly_propose(&b, "seed", "y", ASSEMBLY_EVIDENCE_DESCRIPTOR, 3);
    assembly_stats(&b, &stats);
    CHECK(stats.nodes == 3 && stats.seeds == 1, "stats nodes/seeds");
    CHECK(stats.stable == 1 && stats.provisional == 1, "stats states");
    CHECK(stats.yield_per_mille == 500, "yield exact 500");

    /* Strength bounded under many successes. */
    for (int i = 0; i < 200; i++)
        assembly_record_exchange(&b, "seed", "x", true, 4 + (uint64_t)i);
    bond = bond_of(&b, "seed", "x");
    CHECK(bond.strength <= ASSEMBLY_STRENGTH_MAX, "strength bounded");
    CHECK(bond.state == ASSEMBLY_BOND_STABLE, "still stable");

    if (failures == 0) printf("test_assembly: OK\n");
    return failures ? 1 : 0;
}
