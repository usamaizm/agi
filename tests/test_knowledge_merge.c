/* Milestone C, Stage D: knowledge_load_merge + ltm_reload.
 *
 * The reload path must never silently drop live state: a merge
 * appends only exact-new facts, and a malformed or missing file
 * leaves the live stores untouched. Runs from the repository root
 * (like tests/test_state_manager.c); the knowledge.dat / ltm.dat
 * files it writes are removed at the end.
 */
#include "knowledge.h"
#include "long_term_memory.h"
#include "resource.h"
#include "language.h"
#include "event_bus.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* knowledge.c references the language singleton in knowledge_run;
 * this test never calls knowledge_run, so a stub satisfies the link
 * (the same stub pattern tests/test_state_manager.c uses). */
LanguageState* language_module_state(void) { return NULL; }

/* knowledge_graph.c publishes knowledge-change events on the event
 * bus (full build, no KG_CORE_ONLY); this test never triggers a
 * publish, so stubs satisfy the link (the same pattern
 * tests/test_migration.c uses). */
EventBusState* event_bus_module_state(void) { return NULL; }
int event_bus_publish(EventBusState* bus, EventBusType type, const char* source,
                      const char* payload) {
    (void)bus; (void)type; (void)source; (void)payload;
    return -1;
}

static void write_text(const char* path, const char* text) {
    FILE* file = fopen(path, "w");
    assert(file != NULL);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
}

int main(void) {
    /* Module lifecycle callbacks must tolerate an absent state pointer. */
    knowledge_init(NULL);
    knowledge_run(NULL);

    remove("knowledge.dat");
    remove("ltm.dat");

    /* --- knowledge_load_merge --- */
    KnowledgeState k;
    memset(&k, 0, sizeof(k));
    knowledge_add(&k, "fact two", -1);
    knowledge_add(&k, "fact three", -1);
    assert(k.fact_count == 2);

    /* A corrupted live count is rejected before any merge scan or
     * mutation; the invalid state remains untouched for diagnosis. */
    write_text("knowledge.dat", "1\nnew fact\n");
    k.fact_count = MAX_FACTS + 1;
    assert(knowledge_load_merge(&k) == -1);
    assert(k.fact_count == MAX_FACTS + 1);
    k.fact_count = 2;

    /* Invalid counts must be rejected consistently by every public
     * fact-count reader/writer, not just by the merge loop. */
    k.fact_count = -1;
    assert(knowledge_load_merge(&k) == -1);
    assert(knowledge_add(&k, "blocked", -1) == -1);
    assert(knowledge_teach(&k, "blocked = rule") == KNOWLEDGE_TEACH_INVALID);
    assert(!knowledge_query(&k, "fact"));
    assert(knowledge_count(&k) == 0);
    assert(knowledge_get_progress(&k) == 0.0f);
    k.fact_count = MAX_FACTS + 1;
    assert(knowledge_load_merge(&k) == -1);
    assert(knowledge_add(&k, "blocked", -1) == -1);
    assert(knowledge_teach(&k, "blocked = rule") == KNOWLEDGE_TEACH_INVALID);
    assert(!knowledge_query(&k, "fact"));
    assert(knowledge_count(&k) == 0);
    assert(knowledge_get_progress(&k) == 0.0f);
    k.fact_count = 2;

    /* Merge appends exact-new facts, keeps live facts, skips exact
     * duplicates. */
    write_text("knowledge.dat", "2\nfact one\nfact two\n");
    assert(knowledge_load_merge(&k) == 1);
    assert(k.fact_count == 3);
    assert(knowledge_query(&k, "fact one"));
    assert(knowledge_query(&k, "fact two"));
    assert(knowledge_query(&k, "fact three"));

    /* Merge is exact-match, not the substring knowledge_query: a
     * fact that merely contains a live fact is still new. */
    write_text("knowledge.dat", "1\nfact two extended\n");
    assert(knowledge_load_merge(&k) == 1);
    assert(k.fact_count == 4);

    /* A file of only exact duplicates merges nothing. */
    write_text("knowledge.dat", "2\nfact one\nfact three\n");
    assert(knowledge_load_merge(&k) == 0);
    assert(k.fact_count == 4);

    /* A malformed file fails and leaves live state untouched. */
    write_text("knowledge.dat", "not-a-count\nfact one\n");
    assert(knowledge_load_merge(&k) == -1);
    assert(k.fact_count == 4);
    assert(knowledge_query(&k, "fact one"));

    /* A missing file fails and leaves live state untouched. */
    remove("knowledge.dat");
    assert(knowledge_load_merge(&k) == -1);
    assert(k.fact_count == 4);
    assert(knowledge_load_merge(NULL) == -1);
    assert(knowledge_load_file(NULL, &k) == -1);
    assert(knowledge_load_file("knowledge.dat", NULL) == -1);

    /* knowledge_load still replaces, but a malformed file no longer
     * zeroes live state (the old behaviour dropped everything). */
    write_text("knowledge.dat", "1\nonly fact\n");
    assert(knowledge_load(&k) == 0);
    assert(k.fact_count == 1);
    assert(knowledge_query(&k, "only fact"));
    write_text("knowledge.dat", "garbage\n");
    assert(knowledge_load(&k) == -1);
    assert(k.fact_count == 1);
    assert(knowledge_query(&k, "only fact"));

    /* knowledge_save round-trips through the new load path. */
    assert(knowledge_save(&k) == 0);
    KnowledgeState restored;
    memset(&restored, 0, sizeof(restored));
    assert(knowledge_load(&restored) == 0);
    assert(restored.fact_count == 1);
    assert(knowledge_query(&restored, "only fact"));
    remove("knowledge.dat");

    /* --- ltm_reload --- */
    assert(ltm_init() == AGI_OK);
    assert(ltm_count() == 0);

    resource* saved = resource_alloc(RESOURCE_TYPE_FACT);
    assert(saved != NULL);
    assert(resource_set_prop(saved, "subject", "kept") == 0 ||
           resource_get_prop(saved, "subject") != NULL);
    int saved_id = ltm_store(saved);
    assert(saved_id > 0);
    assert(ltm_save() == AGI_OK);
    assert(ltm_count() == 1);

    /* An unsaved store is invisible after reload: reload replaces
     * the live pool from disk, it does not merge. */
    resource* unsaved = resource_alloc(RESOURCE_TYPE_FACT);
    assert(unsaved != NULL);
    int unsaved_id = ltm_store(unsaved);
    assert(unsaved_id > 0);
    assert(ltm_count() == 2);
    assert(ltm_reload() == AGI_OK);
    assert(ltm_count() == 1);
    assert(ltm_load((uint32_t)saved_id) != NULL);
    assert(ltm_load((uint32_t)unsaved_id) == NULL);

    /* A corrupt file fails the reload and leaves the live pool
     * untouched. */
    write_text("ltm.dat", "garbage, not a resource pool");
    assert(ltm_reload() == AGI_ERR_IO);
    assert(ltm_count() == 1);
    assert(ltm_load((uint32_t)saved_id) != NULL);

    /* A missing file is not an error: the pool is kept. */
    remove("ltm.dat");
    assert(ltm_reload() == AGI_OK);
    assert(ltm_count() == 1);
    assert(ltm_load((uint32_t)saved_id) != NULL);

    /* ltm_init re-reads instead of appending: a second init on the
     * saved file replaces the pool, it must not duplicate records. */
    assert(ltm_save() == AGI_OK);
    resource* extra = resource_alloc(RESOURCE_TYPE_FACT);
    assert(extra != NULL);
    assert(ltm_store(extra) > 0);
    assert(ltm_count() == 2);
    assert(ltm_init() == AGI_OK);
    assert(ltm_count() == 1);

    remove("knowledge.dat");
    remove("ltm.dat");
    printf("test_knowledge_merge: all checks passed\n");
    return 0;
}
