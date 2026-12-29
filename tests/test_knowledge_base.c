#include "../knowledge_base.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main(void) {
    static KnowledgeBase kb;
    kb_init(&kb);

    /* self_map */
    CHECK(kb_map_add_node(&kb, "cognition", KB_NODE_MODULE, KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_OK);
    CHECK(kb_map_add_node(&kb, "io", KB_NODE_MODULE, KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_OK);
    CHECK(kb_map_add_node(&kb, "legacy-isa", KB_NODE_LEGACY, KB_TIER_UNKNOWN, KB_PRESENCE_UNKNOWN) == KB_OK);
    CHECK(kb_map_add_node(&kb, "cognition", KB_NODE_MODULE, KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_ERR_DUPLICATE);
    CHECK(kb_map_add_node(&kb, "", KB_NODE_MODULE, KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_ERR_INVALID);
    CHECK(kb_map_add_edge(&kb, "io", "cognition", "observation", 0) == KB_OK);
    CHECK(kb_map_add_edge(&kb, "io", "cognition", "observation", 1) == KB_ERR_DUPLICATE);
    CHECK(kb_map_add_edge(&kb, "io", "ghost", "x", 0) == KB_ERR_NOT_FOUND);
    CHECK(kb_map_add_edge(&kb, "io", "io", "x", 0) == KB_ERR_INVALID);
    CHECK(kb_map_count_tier(&kb, KB_TIER_KEYSTONE) == 2);
    char names[4][KB_NAME_MAX];
    CHECK(kb_map_neighbors(&kb, "cognition", names, 4) == 1);
    CHECK(strcmp(names[0], "io") == 0);
    CHECK(kb_map_neighbors(&kb, "ghost", names, 4) == -1);
    CHECK(kb_map_set_presence(&kb, "legacy-isa", KB_PRESENCE_ABSENT) == KB_OK);
    CHECK(kb_map_find(&kb, "legacy-isa")->presence == KB_PRESENCE_ABSENT);

    /* self_model: VERIFIED needs evidence */
    CHECK(kb_model_set_capability(&kb, "multi-hop", KB_CAP_VERIFIED, "ACCEPTED only", 0) == KB_ERR_STATE);
    CHECK(kb_model_capability(&kb, "multi-hop") == NULL);
    CHECK(kb_model_set_capability(&kb, "multi-hop", KB_CAP_CLAIMED, "ACCEPTED only", 0) == KB_OK);
    CHECK(kb_model_set_capability(&kb, "multi-hop", KB_CAP_VERIFIED, "ACCEPTED only", 3) == KB_OK);
    CHECK(kb_model_capability(&kb, "multi-hop")->evidence == 3);
    CHECK(kb_model_set_capability(&kb, "hardware", KB_CAP_ABSENT, "no target", 0) == KB_OK);

    /* world_model: PROPOSED entry, basis-gated promotion */
    uint32_t id1 = 0, id2 = 0, id3 = 0;
    int32_t cell[3] = {1, 2, 3};
    CHECK(kb_world_add_fact(&kb, "dog", "is_a", "mammal", "teach", 0.5, NULL, 0, 0, &id1) == KB_OK);
    CHECK(kb_world_fact(&kb, id1)->status == KB_FACT_PROPOSED);
    CHECK(kb_world_add_fact(&kb, "dog", "is_a", "mammal", "teach", 0.5, NULL, 0, 0, NULL) == KB_ERR_DUPLICATE);
    CHECK(kb_world_add_fact(&kb, "x", "y", "z", "s", NAN, NULL, 0, 0, NULL) == KB_ERR_INVALID);
    CHECK(kb_world_add_fact(&kb, "x", "y", "z", "s", 0.5, NULL, 10, 5, NULL) == KB_ERR_INVALID);
    CHECK(kb_world_promote(&kb, id1, KB_BASIS_NONE) == KB_ERR_INVALID);
    CHECK(kb_world_fact(&kb, id1)->status == KB_FACT_PROPOSED);
    CHECK(kb_world_promote(&kb, id1, KB_BASIS_CORROBORATION) == KB_OK);
    CHECK(kb_world_promote(&kb, id1, KB_BASIS_CORROBORATION) == KB_ERR_STATE);
    CHECK(kb_world_add_fact(&kb, "beacon", "located_at", "dock", "sensor", 0.9, cell, 100, 200, &id2) == KB_OK);
    CHECK(kb_world_add_fact(&kb, "beacon", "state", "lit", "sensor", 0.9, NULL, 0, 0, &id3) == KB_OK);

    uint32_t ids[8];
    CHECK(kb_world_query(&kb, "dog", NULL, KB_FACT_ACCEPTED, ids, 8) == 1 && ids[0] == id1);
    CHECK(kb_world_query(&kb, NULL, NULL, KB_FACT_PROPOSED, ids, 8) == 2);
    CHECK(kb_world_query(&kb, NULL, NULL, 99, ids, 8) == -1);
    int32_t lo[3] = {0, 0, 0}, hi[3] = {2, 2, 4};
    CHECK(kb_world_query_box(&kb, lo, hi, 0, ids, 8) == 1 && ids[0] == id2);
    int32_t badlo[3] = {5, 0, 0};
    CHECK(kb_world_query_box(&kb, badlo, hi, 0, ids, 8) == -1);
    CHECK(kb_world_query_at(&kb, 150, 0, ids, 8) == 3);
    CHECK(kb_world_query_at(&kb, 50, 0, ids, 8) == 2);
    CHECK(kb_world_count_status(&kb, KB_FACT_ACCEPTED) == 1);

    /* retraction retained, re-add allowed after retract */
    CHECK(kb_world_retract(&kb, id3) == KB_OK);
    CHECK(kb_world_retract(&kb, id3) == KB_ERR_STATE);
    CHECK(kb_world_count_status(&kb, KB_FACT_RETRACTED) == 1);
    uint32_t id4 = 0;
    CHECK(kb_world_add_fact(&kb, "beacon", "state", "lit", "sensor", 0.8, NULL, 0, 0, &id4) == KB_OK);
    CHECK(id4 > id3);

    /* The final representable ID is issued once; exhaustion must fail
     * closed rather than wrap to zero and later recycle an old identity. */
    kb_init(&kb);
    kb.next_fact_id = UINT32_MAX;
    uint32_t final_id = 0;
    CHECK(kb_world_add_fact(&kb, "last", "id", "available", "test",
                            1.0, NULL, 0, 0, &final_id) == KB_OK);
    CHECK(final_id == UINT32_MAX);
    CHECK(kb.next_fact_id == 0);
    CHECK(kb_world_add_fact(&kb, "next", "id", "unavailable", "test",
                            1.0, NULL, 0, 0, NULL) == KB_ERR_FULL);
    CHECK(kb.fact_count == 1);
    CHECK(kb_world_fact(&kb, UINT32_MAX) != NULL);

    if (failures) { printf("test_knowledge_base: %d failures\n", failures); return 1; }
    printf("test_knowledge_base: OK\n");
    return 0;
}
