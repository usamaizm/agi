#include "../knowledge_base.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* read_all(const char* path, long* out_len) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = malloc((size_t)len + 1);
    if (!buf || fread(buf, 1, (size_t)len, f) != (size_t)len) {
        free(buf); fclose(f); return NULL;
    }
    buf[len] = '\0';
    fclose(f);
    if (out_len) *out_len = len;
    return buf;
}

static int write_all(const char* path, const char* data, size_t len) {
    FILE* f = fopen(path, "wb");
    if (!f) return -1;
    int ok = fwrite(data, 1, len, f) == len;
    if (fclose(f) != 0) ok = 0;
    return ok ? 0 : -1;
}

/* Craft a file with a correct checksum so semantic validation,
 * not the checksum, is what must reject it. */
static int write_crafted(const char* path, const char* body) {
    unsigned long long hash = 1469598103934665603ULL;
    for (const unsigned char* p = (const unsigned char*)body; *p; p++) {
        hash ^= *p;
        hash *= 1099511628211ULL;
    }
    char buf[2048];
    const char* line2 = strchr(body, '\n') + 1;
    const char* nl = strchr(line2, '\n');
    const char* tab = strchr(line2, '\t');
    char count[16];
    size_t clen = (size_t)(nl - tab - 1);
    if (clen >= sizeof(count)) return -1;
    memcpy(count, tab + 1, clen);
    count[clen] = '\0';
    int n = snprintf(buf, sizeof(buf), "%s# END\t%s\t%016llx\n", body, count,
                 hash);
    if (n < 0 || (size_t)n >= sizeof(buf)) return -1;
    return write_all(path, buf, (size_t)n);
}

static int failures;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main(void) {
    static KnowledgeBase kb;
    kb_init(&kb);

    /* self_map */
    CHECK(kb_map_add_node(&kb, "cognition", KB_NODE_MODULE, KB_TIER_KEYSTONE,
        KB_PRESENCE_PRESENT) == KB_OK);
    CHECK(kb_map_add_node(&kb, "io", KB_NODE_MODULE, KB_TIER_KEYSTONE,
        KB_PRESENCE_PRESENT) == KB_OK);
    CHECK(kb_map_add_node(&kb, "legacy-isa", KB_NODE_LEGACY, KB_TIER_UNKNOWN,
        KB_PRESENCE_UNKNOWN) == KB_OK);
    CHECK(kb_map_add_node(&kb, "cognition", KB_NODE_MODULE, KB_TIER_KEYSTONE,
        KB_PRESENCE_PRESENT) == KB_ERR_DUPLICATE);
    CHECK(kb_map_add_node(&kb, "", KB_NODE_MODULE, KB_TIER_KEYSTONE,
        KB_PRESENCE_PRESENT) == KB_ERR_INVALID);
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
    CHECK(kb_model_set_capability(&kb, "multi-hop", KB_CAP_VERIFIED, "ACCEPTED only",
        0) == KB_ERR_STATE);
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
    CHECK(kb_world_add_fact(&kb, "dog", "is_a", "mammal", "teach", 0.5, NULL, 0, 0,
        NULL) == KB_ERR_DUPLICATE);
    CHECK(kb_world_add_fact(&kb, "x", "y", "z", "s", NAN, NULL, 0, 0, NULL) == KB_ERR_INVALID);
    CHECK(kb_world_add_fact(&kb, "x", "y", "z", "s", 0.5, NULL, 10, 5, NULL) == KB_ERR_INVALID);
    CHECK(kb_world_promote(&kb, id1, KB_BASIS_NONE) == KB_ERR_INVALID);
    CHECK(kb_world_fact(&kb, id1)->status == KB_FACT_PROPOSED);
    CHECK(kb_world_promote(&kb, id1, KB_BASIS_CORROBORATION) == KB_OK);
    CHECK(kb_world_promote(&kb, id1, KB_BASIS_CORROBORATION) == KB_ERR_STATE);
    CHECK(kb_world_add_fact(&kb, "beacon", "located_at", "dock", "sensor", 0.9, cell, 100,
        200, &id2) == KB_OK);
    CHECK(kb_world_add_fact(&kb, "beacon", "state", "lit", "sensor", 0.9, NULL, 0, 0,
        &id3) == KB_OK);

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
    CHECK(kb_world_add_fact(&kb, "beacon", "state", "lit", "sensor", 0.8, NULL, 0, 0,
        &id4) == KB_OK);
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

    /* ---- world persistence across invocations ---- */
    const char* path = "tests/test_kb_persist.tmp.dat";
    remove(path);
    kb_init(&kb);
    uint32_t keep = 0;
    CHECK(kb_world_add_fact(&kb, "keep", "is", "here", "test", 0.5,
                            NULL, 0, 0, &keep) == KB_OK);
    CHECK(kb_world_load(&kb, path) == 0); /* missing: untouched */
    CHECK(kb.fact_count == 1 && kb_world_fact(&kb, keep) != NULL);

    kb_init(&kb);
    uint32_t p1 = 0, p2 = 0, p3 = 0;
    int32_t pcell[3] = {-1, 2, 300};
    CHECK(kb_world_add_fact(&kb, "dog", "is_a", "mammal", "teach", 0.5,
                            NULL, 0, 0, &p1) == KB_OK);
    CHECK(kb_world_promote(&kb, p1, KB_BASIS_CORROBORATION) == KB_OK);
    CHECK(kb_world_add_fact(&kb, "a\tb\\c", "located_at", "dock",
                            "sensor", 0.9, pcell, 100, 200, &p2) == KB_OK);
    CHECK(kb_world_add_fact(&kb, "old", "state", "gone", "sensor", 0.7,
                            NULL, 0, 0, &p3) == KB_OK);
    CHECK(kb_world_retract(&kb, p3) == KB_OK);
    CHECK(kb_world_save(&kb, path) == 0);
    CHECK(kb_world_save(&kb, "tests/no-such-dir/x.dat") == -1);
    CHECK(kb_world_save(&kb, NULL) == -1);
    CHECK(kb_world_load(&kb, NULL) == -1);

    static KnowledgeBase kb2;
    kb_init(&kb2);
    CHECK(kb_map_add_node(&kb2, "cognition", KB_NODE_MODULE,
                          KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_OK);
    CHECK(kb_world_load(&kb2, path) == 1);
    CHECK(kb2.fact_count == 3);
    CHECK(kb_map_find(&kb2, "cognition") != NULL); /* self_map preserved */
    /* Import discipline: stored ACCEPTED loads PROPOSED, basis
     * cleared; the file alone never promotes. */
    CHECK(kb_world_fact(&kb2, p1)->status == KB_FACT_PROPOSED);
    CHECK(kb_world_fact(&kb2, p1)->basis == KB_BASIS_NONE);
    CHECK(kb_world_count_status(&kb2, KB_FACT_ACCEPTED) == 0);
    /* Retracted stays retracted; escaped text and spatial round-trip. */
    CHECK(kb_world_fact(&kb2, p3)->status == KB_FACT_RETRACTED);
    const KbFact* esc = kb_world_fact(&kb2, p2);
    CHECK(esc && strcmp(esc->subject, "a\tb\\c") == 0);
    CHECK(esc && esc->has_spatial && esc->cell[0] == -1 &&
          esc->cell[2] == 300 && esc->valid_from == 100 &&
          esc->valid_until == 200);
    /* Ids never reused across invocations; live duplicate rejected. */
    uint32_t p4 = 0;
    CHECK(kb_world_add_fact(&kb2, "dog", "is_a", "mammal", "teach", 0.5,
                            NULL, 0, 0, NULL) == KB_ERR_DUPLICATE);
    CHECK(kb_world_add_fact(&kb2, "cat", "is_a", "mammal", "teach", 0.5,
                            NULL, 0, 0, &p4) == KB_OK);
    CHECK(p4 == p3 + 1);

    /* Tamper/truncation/trailing data: malformed, live untouched. */
    long flen = 0;
    char* orig = read_all(path, &flen);
    CHECK(orig != NULL && flen > 0);
    if (orig) {
        char* tampered = malloc((size_t)flen + 2);
        memcpy(tampered, orig, (size_t)flen + 1);
        char* hit = strstr(tampered, "mammal");
        CHECK(hit != NULL);
        if (hit) hit[0] = 'M'; /* checksum must catch this */
        CHECK(write_all(path, tampered, (size_t)flen) == 0);
        size_t before = kb2.fact_count;
        CHECK(kb_world_load(&kb2, path) == -1);
        CHECK(kb2.fact_count == before);
        CHECK(write_all(path, orig, (size_t)flen - 5) == 0);
        CHECK(kb_world_load(&kb2, path) == -1); /* truncated */
        memcpy(tampered, orig, (size_t)flen);
        tampered[flen] = 'x';
        CHECK(write_all(path, tampered, (size_t)flen + 1) == 0);
        CHECK(kb_world_load(&kb2, path) == -1); /* trailing data */
        free(tampered);
    }
    /* Semantically invalid files with correct checksums reject. */
    CHECK(write_crafted(path,
        "# AGI-KB 1\n2\t1\n1\t2\t0\t0.5\t0\t0\t0\t0\t0\t0\t"
        "dog\tis_a\tmammal\tteach\n") == 0);
    CHECK(kb_world_load(&kb2, path) == -1); /* ACCEPTED, no basis */
    CHECK(write_crafted(path,
        "# AGI-KB 1\n1\t1\n1\t1\t0\t0.5\t0\t0\t0\t0\t0\t0\t"
        "dog\tis_a\tmammal\tteach\n") == 0);
    CHECK(kb_world_load(&kb2, path) == -1); /* next id would reuse */
    CHECK(write_crafted(path,
        "# AGI-KB 1\n3\t2\n1\t1\t0\t0.5\t0\t0\t0\t0\t0\t0\t"
        "dog\tis_a\tmammal\tteach\n"
        "2\t1\t0\t0.5\t0\t0\t0\t0\t0\t0\tdog\tis_a\tmammal\tteach\n") == 0);
    CHECK(kb_world_load(&kb2, path) == -1); /* duplicate live triple */
    CHECK(write_crafted(path,
        "# AGI-KB 1\n2\t1\n1\t1\t0\t1.5\t0\t0\t0\t0\t0\t0\t"
        "dog\tis_a\tmammal\tteach\n") == 0);
    CHECK(kb_world_load(&kb2, path) == -1); /* confidence out of range */
    CHECK(kb2.fact_count == 4); /* untouched through every rejection */

    /* Invalid in-memory state refuses save, previous file intact. */
    CHECK(write_all(path, orig, (size_t)flen) == 0);
    kb2.next_fact_id = 1; /* would reuse ids */
    CHECK(kb_world_save(&kb2, path) == -1);
    long flen2 = 0;
    char* after = read_all(path, &flen2);
    CHECK(after && flen2 == flen && memcmp(after, orig, (size_t)flen) == 0);
    free(after);
    free(orig);

    /* Empty store round-trips. */
    kb_init(&kb);
    CHECK(kb_world_save(&kb, path) == 0);
    kb_init(&kb2);
    CHECK(kb_world_load(&kb2, path) == 1);
    CHECK(kb2.fact_count == 0 && kb2.next_fact_id == 1);
    remove(path);

    if (failures) { printf("test_knowledge_base: %d failures\n", failures); return 1; }
    printf("test_knowledge_base: OK\n");
    return 0;
}
