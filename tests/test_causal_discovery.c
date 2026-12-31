#include "causal_discovery.h"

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

static const CausalConfig CFG = {200, 20, 8, 20};

static const CausalEdge* find_edge(const CausalEdge* edges, size_t count,
                                   int a, int b) {
    for (size_t i = 0; i < count; i++) {
        int f = edges[i].from, t = edges[i].to;
        if ((f == a && t == b) || (f == b && t == a)) return &edges[i];
    }
    return NULL;
}

static void add_vars(CausalData* d, const char* a, const char* b,
                     const char* c) {
    causal_data_init(d);
    CHECK(causal_add_variable(d, a, NULL) == CAUSAL_OK, "add var a");
    CHECK(causal_add_variable(d, b, NULL) == CAUSAL_OK, "add var b");
    if (c) CHECK(causal_add_variable(d, c, NULL) == CAUSAL_OK, "add var c");
}

static void obs(CausalData* d, uint32_t mask) {
    CHECK(causal_record(d, mask, CAUSAL_REGIME_OBSERVE,
                        CAUSAL_NO_TARGET) == CAUSAL_OK,
          "record obs");
}

int main(void) {
    static CausalData d;
    CausalEdge edges[CAUSAL_MAX_EDGES];
    CausalReport rep;

    /* Chain X->Y->Z, 10% flip noise, exact-frequency enumeration.
     * X-Z association must be separated by Y; X-Y and Y-Z stay
     * undirected (association alone never orients). */
    add_vars(&d, "x", "y", "z");
    for (int x = 0; x < 2; x++)
        for (int e1 = 0; e1 < 10; e1++)
            for (int e2 = 0; e2 < 10; e2++) {
                int y = x ^ (e1 == 0);
                int z = y ^ (e2 == 0);
                obs(&d, (uint32_t)(x | (y << 1) | (z << 2)));
            }
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_OK,
          "chain discover");
    CHECK(rep.edges_proposed == 2, "chain: two edges");
    CHECK(rep.pairs_separated == 1, "chain: x-z separated by y");
    CHECK(rep.edges_directed == 0, "chain: no orientation from assoc");
    CHECK(find_edge(edges, rep.edges_proposed, 0, 2) == NULL,
          "chain: no x-z edge");
    for (size_t i = 0; i < rep.edges_proposed; i++)
        CHECK(edges[i].status == CAUSAL_EDGE_PROPOSED,
              "chain: PROPOSED only");

    /* Fork C->X, C->Y: X-Y association separated by C. */
    add_vars(&d, "c", "x", "y");
    for (int c = 0; c < 2; c++)
        for (int e1 = 0; e1 < 10; e1++)
            for (int e2 = 0; e2 < 10; e2++) {
                int x = c ^ (e1 == 0);
                int y = c ^ (e2 == 0);
                obs(&d, (uint32_t)(c | (x << 1) | (y << 2)));
            }
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_OK,
          "fork discover");
    CHECK(rep.edges_proposed == 2 && rep.pairs_separated == 1,
          "fork: x-y separated by c");
    CHECK(find_edge(edges, rep.edges_proposed, 1, 2) == NULL,
          "fork: no x-y edge");

    /* Collider X->Z<-Y (Z = X OR Y), X indep Y: v-structure orients
     * both edges into Z, still PROPOSED. */
    add_vars(&d, "x", "y", "z");
    for (int x = 0; x < 2; x++)
        for (int y = 0; y < 2; y++)
            for (int r = 0; r < 50; r++)
                obs(&d, (uint32_t)(x | (y << 1) | ((x | y) << 2)));
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_OK,
          "collider discover");
    CHECK(rep.edges_proposed == 2 && rep.edges_directed == 2,
          "collider: two directed edges");
    const CausalEdge* xz = find_edge(edges, rep.edges_proposed, 0, 2);
    const CausalEdge* yz = find_edge(edges, rep.edges_proposed, 1, 2);
    CHECK(xz && xz->from == 0 && xz->to == 2 &&
              xz->evidence == CAUSAL_EVIDENCE_V_STRUCTURE,
          "collider: x->z v-structure");
    CHECK(yz && yz->from == 1 && yz->to == 2 &&
              yz->evidence == CAUSAL_EVIDENCE_V_STRUCTURE,
          "collider: y->z v-structure");

    /* Latent confounding: observationally X==Y always, but do(X)
     * does not move Y and do(Y) does not move X. The pair is
     * refuted by intervention, not emitted. */
    add_vars(&d, "x", "y", NULL);
    for (int v = 0; v < 2; v++)
        for (int r = 0; r < 100; r++) obs(&d, (uint32_t)(v | (v << 1)));
    for (int set = 0; set < 2; set++)
        for (int other = 0; other < 2; other++)
            for (int r = 0; r < 50; r++) {
                CHECK(causal_record(&d, (uint32_t)(set | (other << 1)),
                                    CAUSAL_REGIME_INTERVENE, 0) == CAUSAL_OK,
                      "record do(x)");
                CHECK(causal_record(&d, (uint32_t)(other | (set << 1)),
                                    CAUSAL_REGIME_INTERVENE, 1) == CAUSAL_OK,
                      "record do(y)");
            }
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_OK,
          "confounded discover");
    CHECK(rep.edges_proposed == 0, "confounded: no edge emitted");
    CHECK(rep.refuted_by_intervention == 1,
          "confounded: refuted by intervention");

    /* Intervention-only edge: no observational association at all
     * (X constant observationally), but do(X) moves Y. Directed,
     * interventional evidence, PROPOSED. A null do(Y) on X does not
     * erase it (reverse-direction null refutes only Y->X). */
    add_vars(&d, "x", "y", NULL);
    for (int y = 0; y < 2; y++)
        for (int r = 0; r < 100; r++) obs(&d, (uint32_t)(y << 1));
    for (int set = 0; set < 2; set++)
        for (int r = 0; r < 100; r++) {
            int y = set ^ (r % 10 == 0);
            CHECK(causal_record(&d, (uint32_t)(set | (y << 1)),
                                CAUSAL_REGIME_INTERVENE, 0) == CAUSAL_OK,
                  "record do(x) effect");
            CHECK(causal_record(&d, (uint32_t)((r % 2) | (set << 1)),
                                CAUSAL_REGIME_INTERVENE, 1) == CAUSAL_OK,
                  "record do(y) null");
        }
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_OK,
          "intervention discover");
    CHECK(rep.edges_proposed == 1 && rep.edges_directed == 1,
          "intervention: one directed edge");
    CHECK(edges[0].from == 0 && edges[0].to == 1 &&
              edges[0].evidence == CAUSAL_EVIDENCE_INTERVENTION &&
              edges[0].status == CAUSAL_EDGE_PROPOSED &&
              edges[0].effect_permille >= 700,
          "intervention: x->y proposed with effect");

    /* Directed cycle from interventions X->Y, Y->Z, Z->X: the
     * closing edge is conflict-flagged and left undirected. */
    add_vars(&d, "x", "y", "z");
    for (int src = 0; src < 3; src++) {
        int dst = (src + 1) % 3;
        for (int set = 0; set < 2; set++)
            for (int r = 0; r < 50; r++) {
                uint32_t mask = (uint32_t)(set << src) |
                                (uint32_t)(set << dst);
                CHECK(causal_record(&d, mask, CAUSAL_REGIME_INTERVENE,
                                    (uint8_t)src) == CAUSAL_OK,
                      "record cycle do");
            }
    }
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_OK,
          "cycle discover");
    CHECK(rep.edges_proposed == 3 && rep.edges_conflicted == 1 &&
              rep.edges_directed == 2,
          "cycle: closing edge conflicted, undirected");

    /* Insufficient support abstains; it is not independence. */
    add_vars(&d, "x", "y", NULL);
    obs(&d, 0);
    obs(&d, 3);
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_OK,
          "abstain discover");
    CHECK(rep.pairs_abstained == 1 && rep.edges_proposed == 0,
          "abstain: counted, no edge");

    /* Fail-closed validation. */
    add_vars(&d, "x", "y", NULL);
    CHECK(causal_add_variable(&d, "x", NULL) == CAUSAL_ERR_DUPLICATE,
          "duplicate variable rejected");
    CHECK(causal_record(&d, 4, CAUSAL_REGIME_OBSERVE, CAUSAL_NO_TARGET) ==
              CAUSAL_ERR_RANGE,
          "mask bit beyond vars rejected");
    CHECK(causal_record(&d, 0, CAUSAL_REGIME_OBSERVE, 0) ==
              CAUSAL_ERR_INVALID,
          "observe with target rejected");
    CHECK(causal_record(&d, 0, CAUSAL_REGIME_INTERVENE, 7) ==
              CAUSAL_ERR_RANGE,
          "intervene target out of range");
    obs(&d, 0);
    CHECK(causal_add_variable(&d, "late", NULL) == CAUSAL_ERR_INVALID,
          "variable after samples rejected");
    CausalConfig bad = CFG;
    bad.min_effect_permille = 0;
    CHECK(causal_discover(&d, &bad, edges, CAUSAL_MAX_EDGES, &rep) ==
              CAUSAL_ERR_INVALID,
          "zero effect floor rejected");

    /* Undersized output: ERR_FULL, outputs untouched. */
    add_vars(&d, "x", "y", "z");
    for (int x = 0; x < 2; x++)
        for (int y = 0; y < 2; y++)
            for (int r = 0; r < 50; r++)
                obs(&d, (uint32_t)(x | (y << 1) | ((x | y) << 2)));
    CausalEdge sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    CausalEdge one = sentinel;
    CausalReport rep_before;
    memset(&rep_before, 0x5A, sizeof(rep_before));
    CausalReport rep2 = rep_before;
    CHECK(causal_discover(&d, &CFG, &one, 1, &rep2) == CAUSAL_ERR_FULL,
          "undersized cap rejected");
    CHECK(memcmp(&one, &sentinel, sizeof(one)) == 0 &&
              memcmp(&rep2, &rep_before, sizeof(rep2)) == 0,
          "undersized cap: outputs untouched");

    /* Determinism: same data, same graph, byte for byte. */
    CausalEdge again[CAUSAL_MAX_EDGES];
    CausalReport rep3;
    CHECK(causal_discover(&d, &CFG, edges, CAUSAL_MAX_EDGES, &rep) ==
                  CAUSAL_OK &&
              causal_discover(&d, &CFG, again, CAUSAL_MAX_EDGES, &rep3) ==
                  CAUSAL_OK,
          "determinism discover");
    CHECK(memcmp(edges, again, rep.edges_proposed * sizeof(CausalEdge)) ==
              0,
          "determinism: identical edges");

    if (failures == 0) printf("test_causal_discovery: OK\n");
    return failures ? 1 : 0;
}
