#include "semantic_memory.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include "knowledge_graph.h"
#include <math.h>
#include <string.h>
#include <time.h>

static SemanticMemoryState state = {0};

void semantic_memory_init(void* state_ptr) {
    SemanticMemoryState* sm = (SemanticMemoryState*)state_ptr;
    if (!sm) return;
    memset(sm, 0, sizeof(SemanticMemoryState));
}

void semantic_memory_run(void* state_ptr) {
    /* Semantic memory is a cache over the canonical assertion store.
     * A scheduler tick is observational only: it must not fabricate
     * confidence updates or emit reward signals without evidence. */
    (void)state_ptr;
}

void semantic_memory_cleanup(void* state_ptr) {
    (void)state_ptr;
}

/* Milestone C (design §2.1, OQ6): semantic_memory is a read cache over
 * the canonical assertion store, not a second authority. add_concept /
 * add_relation write a canonical assertion first (status PROPOSED) and
 * mirror it into the local arrays only when that write succeeds; if
 * the canonical write fails the local cache is left untouched. The
 * local arrays keep their existing shapes, counts, and return values
 * (index of the new or updated entry, -1 on failure). */

static float semantic_memory_clamp_confidence(float confidence) {
    if (confidence < 0.0f) return 0.0f;
    if (confidence > 1.0f) return 1.0f;
    return confidence; /* NaN survives the clamps; kg_assert_add rejects it */
}

static void semantic_memory_new_assertion(Assertion* a, const char* subject,
                                          const char* predicate,
                                          const char* object,
                                          AssertionCategory category,
                                          float confidence) {
    memset(a, 0, sizeof(*a));
    strncpy(a->subject, subject, sizeof(a->subject) - 1);
    a->subject[sizeof(a->subject) - 1] = '\0';
    strncpy(a->predicate, predicate, sizeof(a->predicate) - 1);
    a->predicate[sizeof(a->predicate) - 1] = '\0';
    strncpy(a->object, object, sizeof(a->object) - 1);
    a->object[sizeof(a->object) - 1] = '\0';
    a->category = category;
    a->source_type = SRC_API;
    strncpy(a->source_id, "semantic_memory", sizeof(a->source_id) - 1);
    a->source_id[sizeof(a->source_id) - 1] = '\0';
    strncpy(a->method, "semantic_memory", sizeof(a->method) - 1);
    a->method[sizeof(a->method) - 1] = '\0';
    a->episode_id = -1;
    a->confidence = semantic_memory_clamp_confidence(confidence);
    a->status = ASSERT_PROPOSED;
    a->created_at = time(NULL);
    a->updated_at = a->created_at;
    a->supersedes_id = -1;
    a->retracts_id = -1;
    a->premise_count = 0;
}

int semantic_memory_add_concept(SemanticMemoryState* sm, const char* concept, const char* category, float confidence) {
    if (!sm || !concept || !category || concept[0] == '\0' ||
        category[0] == '\0' ||
        strlen(concept) >= sizeof(sm->concepts[0].concept) ||
        strlen(category) >= sizeof(sm->concepts[0].category)) return -1;
    Assertion a;
    semantic_memory_new_assertion(&a, concept, "is_a", category,
                                  ASSERT_FORMAL, confidence);
    /* Check the cache has room for a new entry before writing the
     * canonical assertion, so a full cache cannot leave a canonical
     * write unmirrored. (An update of an existing entry needs no room.) */
    int existing = -1;
    for (int i = 0; i < sm->concept_count; i++) {
        if (strcmp(sm->concepts[i].concept, concept) == 0) {
            existing = i;
            break;
        }
    }
    if (existing < 0 && sm->concept_count >= SEMANTIC_MEMORY_MAX_CONCEPTS)
        return -1;
    if (kg_assert_add(&a) < 0) return -1;
    if (existing >= 0) {
        strncpy(sm->concepts[existing].category, category, sizeof(sm->concepts[existing].category) - 1);
        sm->concepts[existing].category[sizeof(sm->concepts[existing].category) - 1] = '\0';
        sm->concepts[existing].confidence = a.confidence;
        return existing;
    }
    SemanticConcept* c = &sm->concepts[sm->concept_count++];
    strncpy(c->concept, concept, sizeof(c->concept) - 1);
    c->concept[sizeof(c->concept) - 1] = '\0';
    strncpy(c->category, category, sizeof(c->category) - 1);
    c->category[sizeof(c->category) - 1] = '\0';
    c->confidence = a.confidence;
    return sm->concept_count - 1;
}

int semantic_memory_add_relation(SemanticMemoryState* sm, const char* from, const char* relation, const char* to, float strength) {
    if (!sm || !from || !relation || !to || from[0] == '\0' ||
        relation[0] == '\0' || to[0] == '\0' ||
        strlen(from) >= sizeof(sm->relations[0].from) ||
        strlen(relation) >= sizeof(sm->relations[0].relation) ||
        strlen(to) >= sizeof(sm->relations[0].to) ||
        sm->relation_count >= SEMANTIC_MEMORY_MAX_RELATIONS) return -1;
    Assertion a;
    semantic_memory_new_assertion(&a, from, relation, to,
                                  ASSERT_INTERPRETIVE, strength);
    if (kg_assert_add(&a) < 0) return -1;
    SemanticRelation* r = &sm->relations[sm->relation_count++];
    strncpy(r->from, from, sizeof(r->from) - 1);
    r->from[sizeof(r->from) - 1] = '\0';
    strncpy(r->relation, relation, sizeof(r->relation) - 1);
    r->relation[sizeof(r->relation) - 1] = '\0';
    strncpy(r->to, to, sizeof(r->to) - 1);
    r->to[sizeof(r->to) - 1] = '\0';
    r->strength = a.confidence;
    return sm->relation_count - 1;
}

/* True when the canonical store holds a non-disputed, non-retracted
 * assertion for (concept, is_a, category). A DISPUTED category is
 * contested, not settled; a missing one (all retracted, or never
 * written) is stale. PROPOSED counts as uncontested: semantic_memory
 * itself writes PROPOSED assertions, so requiring ACCEPTED would make
 * every cached entry unreadable. */
static int semantic_memory_category_settled(const char* concept,
                                            const char* category) {
    Assertion found[4];
    int n = kg_assert_query_all(concept, "is_a", category, -1, found, 4);
    if (n <= 0) return 0;
    for (int i = 0; i < n; i++) {
        if (found[i].status != ASSERT_DISPUTED) return 1;
    }
    return 0;
}

const SemanticConcept* semantic_memory_find_concept(SemanticMemoryState* sm, const char* concept) {
    if (!sm || !concept) return NULL;
    for (int i = 0; i < sm->concept_count; i++) {
        if (strcmp(sm->concepts[i].concept, concept) == 0) {
            /* Finding (5): the cache is not an authority. The canonical
             * store may have marked this category DISPUTED (or retracted
             * it) since it was mirrored; presenting a disputed category
             * as settled hides the conflict. Drop the stale entry and
             * report the concept as unknown. */
            if (!semantic_memory_category_settled(concept, sm->concepts[i].category)) {
                for (int j = i + 1; j < sm->concept_count; ++j)
                    sm->concepts[j - 1] = sm->concepts[j];
                --sm->concept_count;
                return NULL;
            }
            return &sm->concepts[i];
        }
    }
    /* Cache miss: fall back to the canonical store and mirror a hit
     * into the local cache so the next lookup is local. A DISPUTED
     * assertion is not a settled answer, so the fallback skips disputed
     * twins and mirrors the first uncontested one; if every match is
     * disputed, the concept is unknown. A hit whose category does not
     * fit the cache, or a full cache, returns NULL rather than a
     * pointer to a temporary. */
    if (concept[0] == '\0' ||
        strlen(concept) >= sizeof(sm->concepts[0].concept)) return NULL;
    Assertion found[4];
    int n = kg_assert_query_all(concept, "is_a", NULL, -1, found, 4);
    if (n <= 0) return NULL;
    const Assertion* settled = NULL;
    for (int i = 0; i < n; i++) {
        if (found[i].status != ASSERT_DISPUTED) { settled = &found[i]; break; }
    }
    if (!settled) return NULL;
    if (strlen(settled->object) >= sizeof(sm->concepts[0].category)) return NULL;
    if (sm->concept_count >= SEMANTIC_MEMORY_MAX_CONCEPTS) return NULL;
    SemanticConcept* c = &sm->concepts[sm->concept_count++];
    strncpy(c->concept, concept, sizeof(c->concept) - 1);
    c->concept[sizeof(c->concept) - 1] = '\0';
    strncpy(c->category, settled->object, sizeof(c->category) - 1);
    c->category[sizeof(c->category) - 1] = '\0';
    c->confidence = semantic_memory_clamp_confidence(settled->confidence);
    return c;
}

SemanticMemoryState* semantic_memory_module_state(void) {
    return &state;
}

Module* semantic_memory_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "semantic_memory", &state, semantic_memory_init, semantic_memory_run, semantic_memory_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: nonempty,
 * NUL-terminated within the field, zero-padded past the NUL. */
static int semantic_memory_text_field(const char* field, size_t size) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || nul == field) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int semantic_memory_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(SemanticMemoryCmdMsg)) return -1;
        SemanticMemoryCmdMsg cmd; memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != SEMANTIC_MEMORY_CMD_MAGIC || msg->is_remote) return -1;
        int result = -1; const char* text = NULL;
        if (cmd.op == SEMANTIC_MEMORY_CMD_ADD_RELATION) {
            if (semantic_memory_text_field(cmd.from,sizeof(cmd.from)) &&
                semantic_memory_text_field(cmd.relation,sizeof(cmd.relation)) &&
                semantic_memory_text_field(cmd.to,sizeof(cmd.to)) &&
                isfinite(cmd.strength) && cmd.strength >= 0.0f && cmd.strength <= 1.0f) {
                result = semantic_memory_add_relation(&state, cmd.from, cmd.relation, cmd.to, cmd.strength) < 0 ? -1 : 0;
                if (result == 0) text = cmd.to;
            }
        } else if (cmd.op == SEMANTIC_MEMORY_CMD_FIND_CONCEPT) {
            if (semantic_memory_text_field(cmd.from,sizeof(cmd.from))) {
                const SemanticConcept* found = semantic_memory_find_concept(&state, cmd.from);
                result = found ? 0 : -1;
                if (found) text = found->concept;
            }
        }
        proto_reply_module("semantic_memory", msg, cmd.op, result, 0,
                           result == 0 ? cmd.strength : 0, text);
        return result;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SemanticConceptMsg)) {
        return -1;
    }
    SemanticConceptMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!semantic_memory_text_field(payload.concept,
                                    sizeof(payload.concept)) ||
        !semantic_memory_text_field(payload.category,
                                    sizeof(payload.category)) ||
        !isfinite(payload.confidence) || payload.confidence < 0.0f ||
        payload.confidence > 1.0f) {
        return -1;
    }
    return semantic_memory_add_concept(&state, payload.concept,
                                       payload.category,
                                       payload.confidence) < 0 ? -1 : 0;
}
