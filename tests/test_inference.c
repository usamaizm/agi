/* tests/test_inference.c — transitive closure, symmetry, derived-link
 * marking (Milestone C, design §2.4, §11.2).
 *
 * Covers: closure correctness (link_causes / link_is_a close, link_related
 * does NOT close), symmetry skips asymmetric types (causes/is_a never get
 * a reverse edge), derived-link marking (derived=1, method
 * "transitive-closure", DERIVED assertion with confidence = product of
 * premise edge strengths x 0.9 and resolvable premise_ids), determinism
 * (a second closure run adds nothing; an identical second chain derives
 * an identical confidence).
 *
 * The test chdirs into a temp dir first: the closure and symmetry save
 * semantic_web.dat on every inferred link.
 */
#include "inference.h"
#include "knowledge_graph.h"
#include "semantic_web.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Assertion mk(const char *s, const char *p, const char *o, float conf) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = ASSERT_INTERPRETIVE;
    a.source_type = SRC_TEXT_PARSE;
    strcpy(a.source_id, "inference-fixture");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = conf;
    a.status = ASSERT_ACCEPTED;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    a.premise_count = 0;
    return a;
}

static int64_t add(Assertion a) {
    int64_t id = kg_assert_add(&a);
    assert(id > 0);
    return id;
}

/* Find one edge from `from` to `to` of the given type; NULL if absent. */
static const web_edge *find_edge(const char *from, const char *to,
                                 link_type type) {
    int fi = semantic_web_find(from);
    int ti = semantic_web_find(to);
    if (fi < 0 || ti < 0) return NULL;
    const web_node *w = semantic_web_node(fi);
    for (int e = 0; e < w->edge_count; e++)
        if (w->edges[e].target == ti && w->edges[e].type == type)
            return &w->edges[e];
    return NULL;
}

int main(void) {
    char tmpl[] = "/tmp/agi-inference-test-XXXXXX";
    assert(mkdtemp(tmpl) != NULL);
    assert(chdir(tmpl) == 0);

    assert(kg_init() == 0);
    inference_init();
    assert(semantic_web_init() == AGI_OK);

    /* Premise assertions in the canonical store (so the derived
     * assertions can list resolvable premise ids). */
    int64_t ab_id = add(mk("a", "causes", "b", 0.9f));
    int64_t bc_id = add(mk("b", "causes", "c", 0.8f));
    int64_t mn_id = add(mk("m", "is_a", "n", 0.9f));
    int64_t no_id = add(mk("n", "is_a", "o", 0.8f));

    /* Two closable chains + one related chain that must NOT close. */
    semantic_web_link_by_name("a", "b", link_causes);
    semantic_web_link_by_name("b", "c", link_causes);
    semantic_web_link_by_name("m", "n", link_is_a);
    semantic_web_link_by_name("n", "o", link_is_a);
    semantic_web_link_by_name("x", "y", link_related);
    semantic_web_link_by_name("y", "z", link_related);

    /* A parallel edge of another type must not block causal closure. */
    semantic_web_link_by_name("u", "v", link_causes);
    semantic_web_link_by_name("v", "w", link_causes);
    semantic_web_link_by_name("u", "w", link_related);

    /* Sanity: the feed links are one-directional for causes/is_a and
     * bidirectional for related. */
    assert(semantic_web_connection_strength(semantic_web_find("b"),
                                            semantic_web_find("a")) == 0.0f);
    assert(semantic_web_connection_strength(semantic_web_find("y"),
                                            semantic_web_find("x")) > 0.0f);

    int made = inference_transitive_closure();
    assert(made == 3); /* a->c, m->o, and u->w despite u->w related */

    /* Closure correctness: the derived links exist at strength 0.5. */
    assert(semantic_web_connection_strength(semantic_web_find("a"),
                                            semantic_web_find("c")) == 0.5f);
    assert(semantic_web_connection_strength(semantic_web_find("m"),
                                            semantic_web_find("o")) == 0.5f);
    /* link_related is NOT transitive: no x->z edge. */
    assert(semantic_web_connection_strength(semantic_web_find("x"),
                                            semantic_web_find("z")) == 0.0f);
    assert(find_edge("x", "z", link_related) == NULL);
    assert(find_edge("u", "w", link_related) != NULL);
    assert(find_edge("u", "w", link_causes) != NULL);

    /* Derived-link marking on the web. */
    const web_edge *ac = find_edge("a", "c", link_causes);
    assert(ac != NULL);
    assert(ac->derived == 1);
    assert(strcmp(ac->method, "transitive-closure") == 0);
    const web_edge *mo = find_edge("m", "o", link_is_a);
    assert(mo != NULL);
    assert(mo->derived == 1);
    assert(strcmp(mo->method, "transitive-closure") == 0);
    /* The learned premise links stay learned. */
    const web_edge *ab = find_edge("a", "b", link_causes);
    assert(ab != NULL && ab->derived == 0);
    assert(strcmp(ab->method, "learned") == 0);

    /* DERIVED assertions: confidence = product of premise edge strengths
     * (0.5 x 0.5) x 0.9 = 0.225, with resolvable premise ids. */
    Assertion derived[2];
    assert(kg_assert_query_all("a", "causes", "c", -1, derived, 2) == 1);
    assert(fabsf(derived[0].confidence - 0.225f) < 0.000001f);
    assert(derived[0].source_type == SRC_INFERENCE);
    assert(strcmp(derived[0].derivation_method, "transitive-closure") == 0);
    assert(derived[0].premise_count == 2);
    Assertion prem;
    assert(kg_assert_get(derived[0].premise_ids[0], &prem) == 0);
    assert(prem.id == (uint64_t)ab_id);
    assert(kg_assert_get(derived[0].premise_ids[1], &prem) == 0);
    assert(prem.id == (uint64_t)bc_id);
    uint64_t ac_assert_id = derived[0].id;

    assert(kg_assert_query_all("m", "is_a", "o", -1, derived, 2) == 1);
    assert(fabsf(derived[0].confidence - 0.225f) < 0.000001f);
    assert(derived[0].category == ASSERT_FORMAL);
    assert(derived[0].premise_count == 2);
    assert(kg_assert_get(derived[0].premise_ids[0], &prem) == 0);
    assert(prem.id == (uint64_t)mn_id);
    assert(kg_assert_get(derived[0].premise_ids[1], &prem) == 0);
    assert(prem.id == (uint64_t)no_id);
    printf("[inference] closure: a->c and m->o derived at 0.225 "
           "(0.5*0.5*0.9), premises resolve; x->z (related) not closed\n");

    /* Symmetry skips asymmetric types: no reverse causes/is_a edge is
     * ever created, and a second symmetry pass adds nothing (the related
     * edges are already bidirectional). */
    assert(inference_symmetry() == 0);
    assert(semantic_web_connection_strength(semantic_web_find("c"),
                                            semantic_web_find("a")) == 0.0f);
    assert(semantic_web_connection_strength(semantic_web_find("o"),
                                            semantic_web_find("m")) == 0.0f);
    assert(find_edge("c", "a", link_causes) == NULL);
    assert(find_edge("o", "m", link_is_a) == NULL);

    /* Symmetry DOES add the reverse of a one-directional symmetric-type
     * edge. */
    int p = semantic_web_get_or_create("p");
    int q = semantic_web_get_or_create("q");
    semantic_web_link(p, q, link_related);
    /* An opposite-direction edge of another type must not suppress the
     * reverse related edge. */
    semantic_web_link(q, p, link_causes);
    assert(semantic_web_connection_strength(q, p) == 0.0f);
    assert(inference_symmetry() == 1);
    assert(semantic_web_connection_strength(q, p) > 0.0f);
    assert(find_edge("q", "p", link_related) != NULL);
    printf("[inference] symmetry: skips causes/is_a, mirrors related\n");

    /* Determinism: a second closure run adds nothing and changes nothing. */
    assert(inference_transitive_closure() == 0);
    assert(kg_assert_query_all("a", "causes", "c", -1, derived, 2) == 1);
    assert(derived[0].id == ac_assert_id);
    assert(fabsf(derived[0].confidence - 0.225f) < 0.000001f);
    assert(semantic_web_connection_strength(semantic_web_find("a"),
                                            semantic_web_find("c")) == 0.5f);

    /* An identical second chain derives an identical confidence. */
    add(mk("d1", "causes", "e1", 0.9f));
    add(mk("e1", "causes", "f1", 0.8f));
    semantic_web_link_by_name("d1", "e1", link_causes);
    semantic_web_link_by_name("e1", "f1", link_causes);
    assert(inference_transitive_closure() == 1);
    assert(kg_assert_query_all("d1", "causes", "f1", -1, derived, 2) == 1);
    assert(fabsf(derived[0].confidence - 0.225f) < 0.000001f);
    assert(derived[0].premise_count == 2);
    printf("[inference] determinism: re-run adds 0, identical chain "
           "derives identical 0.225\n");

    kg_cleanup();
    char cmd[320];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", tmpl);
    assert(system(cmd) == 0);
    printf("test_inference: PASS\n");
    return 0;
}
