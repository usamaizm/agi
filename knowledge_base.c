#include "knowledge_base.h"

#include <math.h>
#include <string.h>

static int valid_text(const char* s, size_t max) {
    if (!s || !s[0]) return 0;
    size_t n = strlen(s);
    return n < max;
}

static int copy_text(char* dst, size_t max, const char* src) {
    if (!valid_text(src, max)) return 0;
    memset(dst, 0, max);
    memcpy(dst, src, strlen(src));
    return 1;
}

void kb_init(KnowledgeBase* kb) {
    if (!kb) return;
    memset(kb, 0, sizeof(*kb));
    kb->next_fact_id = 1;
}

int kb_map_add_node(KnowledgeBase* kb, const char* name, KbNodeKind kind,
                    KbTier tier, KbPresence presence) {
    if (!kb || !valid_text(name, KB_NAME_MAX)) return KB_ERR_INVALID;
    if (kind < KB_NODE_MODULE || kind > KB_NODE_LEGACY) return KB_ERR_INVALID;
    if (tier < KB_TIER_UNKNOWN || tier > KB_TIER_REMOVE) return KB_ERR_INVALID;
    if (presence < KB_PRESENCE_UNKNOWN || presence > KB_PRESENCE_ABSENT) return KB_ERR_INVALID;
    if (kb_map_find(kb, name)) return KB_ERR_DUPLICATE;
    if (kb->node_count >= KB_MAX_NODES) return KB_ERR_FULL;
    KbNode* n = &kb->nodes[kb->node_count];
    memset(n, 0, sizeof(*n));
    copy_text(n->name, KB_NAME_MAX, name);
    n->kind = kind; n->tier = tier; n->presence = presence;
    kb->node_count++;
    return KB_OK;
}

const KbNode* kb_map_find(const KnowledgeBase* kb, const char* name) {
    if (!kb || !name) return NULL;
    for (size_t i = 0; i < kb->node_count; i++)
        if (strcmp(kb->nodes[i].name, name) == 0) return &kb->nodes[i];
    return NULL;
}

int kb_map_set_presence(KnowledgeBase* kb, const char* name, KbPresence presence) {
    if (!kb || presence < KB_PRESENCE_UNKNOWN || presence > KB_PRESENCE_ABSENT)
        return KB_ERR_INVALID;
    const KbNode* found = kb_map_find(kb, name);
    if (!found) return KB_ERR_NOT_FOUND;
    ((KbNode*)found)->presence = presence;
    return KB_OK;
}

int kb_map_add_edge(KnowledgeBase* kb, const char* from, const char* to,
                    const char* relation, int learned) {
    if (!kb || !valid_text(relation, KB_NAME_MAX)) return KB_ERR_INVALID;
    if (learned != 0 && learned != 1) return KB_ERR_INVALID;
    if (!kb_map_find(kb, from) || !kb_map_find(kb, to)) return KB_ERR_NOT_FOUND;
    if (strcmp(from, to) == 0) return KB_ERR_INVALID;
    for (size_t i = 0; i < kb->edge_count; i++) {
        KbEdge* e = &kb->edges[i];
        if (strcmp(e->from, from) == 0 && strcmp(e->to, to) == 0 &&
            strcmp(e->relation, relation) == 0)
            return KB_ERR_DUPLICATE;
    }
    if (kb->edge_count >= KB_MAX_EDGES) return KB_ERR_FULL;
    KbEdge* e = &kb->edges[kb->edge_count];
    memset(e, 0, sizeof(*e));
    copy_text(e->from, KB_NAME_MAX, from);
    copy_text(e->to, KB_NAME_MAX, to);
    copy_text(e->relation, KB_NAME_MAX, relation);
    e->learned = learned;
    kb->edge_count++;
    return KB_OK;
}

int kb_map_neighbors(const KnowledgeBase* kb, const char* name,
                     char (*out)[KB_NAME_MAX], size_t cap) {
    if (!kb || !kb_map_find(kb, name)) return -1;
    if (cap > 0 && !out) return -1;
    int total = 0;
    for (size_t i = 0; i < kb->edge_count; i++) {
        const char* other = NULL;
        if (strcmp(kb->edges[i].from, name) == 0) other = kb->edges[i].to;
        else if (strcmp(kb->edges[i].to, name) == 0) other = kb->edges[i].from;
        if (!other) continue;
        int seen = 0;
        for (size_t j = 0; j < i && !seen; j++) {
            const char* o2 = NULL;
            if (strcmp(kb->edges[j].from, name) == 0) o2 = kb->edges[j].to;
            else if (strcmp(kb->edges[j].to, name) == 0) o2 = kb->edges[j].from;
            if (o2 && strcmp(o2, other) == 0) seen = 1;
        }
        if (seen) continue;
        if (out && (size_t)total < cap) copy_text(out[total], KB_NAME_MAX, other);
        total++;
    }
    return total;
}

size_t kb_map_count_tier(const KnowledgeBase* kb, KbTier tier) {
    if (!kb) return 0;
    size_t n = 0;
    for (size_t i = 0; i < kb->node_count; i++)
        if (kb->nodes[i].tier == tier) n++;
    return n;
}

int kb_model_set_capability(KnowledgeBase* kb, const char* name,
                            KbCapabilityLevel level, const char* limit,
                            uint32_t evidence) {
    if (!kb || !valid_text(name, KB_NAME_MAX)) return KB_ERR_INVALID;
    if (level < KB_CAP_UNKNOWN || level > KB_CAP_ABSENT) return KB_ERR_INVALID;
    if (limit && strlen(limit) >= KB_TEXT_MAX) return KB_ERR_INVALID;
    /* VERIFIED requires evidence; assertion alone is CLAIMED. */
    if (level == KB_CAP_VERIFIED && evidence == 0) return KB_ERR_STATE;
    KbCapability* c = (KbCapability*)kb_model_capability(kb, name);
    if (!c) {
        if (kb->capability_count >= KB_MAX_CAPABILITIES) return KB_ERR_FULL;
        c = &kb->capabilities[kb->capability_count++];
        memset(c, 0, sizeof(*c));
        copy_text(c->name, KB_NAME_MAX, name);
    }
    c->level = level;
    c->evidence = evidence;
    memset(c->limit, 0, KB_TEXT_MAX);
    if (limit && limit[0]) memcpy(c->limit, limit, strlen(limit));
    return KB_OK;
}

const KbCapability* kb_model_capability(const KnowledgeBase* kb, const char* name) {
    if (!kb || !name) return NULL;
    for (size_t i = 0; i < kb->capability_count; i++)
        if (strcmp(kb->capabilities[i].name, name) == 0) return &kb->capabilities[i];
    return NULL;
}

int kb_world_add_fact(KnowledgeBase* kb, const char* subject, const char* predicate,
                      const char* object, const char* source, double confidence,
                      const int32_t* cell_or_null, int64_t valid_from,
                      int64_t valid_until, uint32_t* out_id) {
    if (!kb || !valid_text(subject, KB_NAME_MAX) ||
        !valid_text(predicate, KB_NAME_MAX) || !valid_text(object, KB_NAME_MAX) ||
        !valid_text(source, KB_NAME_MAX)) return KB_ERR_INVALID;
    /* Zero is the exhausted sentinel. Never wrap and recycle a fact ID. */
    if (kb->next_fact_id == 0) return KB_ERR_FULL;
    if (!isfinite(confidence) || confidence < 0.0 || confidence > 1.0)
        return KB_ERR_INVALID;
    if (valid_from < 0 || valid_until < 0) return KB_ERR_INVALID;
    if (valid_until != 0 && valid_from != 0 && valid_until < valid_from)
        return KB_ERR_INVALID;
    for (size_t i = 0; i < kb->fact_count; i++) {
        KbFact* f = &kb->facts[i];
        if (f->status != KB_FACT_RETRACTED &&
            strcmp(f->subject, subject) == 0 &&
            strcmp(f->predicate, predicate) == 0 &&
            strcmp(f->object, object) == 0)
            return KB_ERR_DUPLICATE;
    }
    if (kb->fact_count >= KB_MAX_FACTS) return KB_ERR_FULL;
    KbFact* f = &kb->facts[kb->fact_count++];
    memset(f, 0, sizeof(*f));
    f->id = kb->next_fact_id;
    if (kb->next_fact_id == UINT32_MAX) kb->next_fact_id = 0;
    else kb->next_fact_id++;
    copy_text(f->subject, KB_NAME_MAX, subject);
    copy_text(f->predicate, KB_NAME_MAX, predicate);
    copy_text(f->object, KB_NAME_MAX, object);
    copy_text(f->source, KB_NAME_MAX, source);
    f->status = KB_FACT_PROPOSED;
    f->basis = KB_BASIS_NONE;
    f->confidence = confidence;
    if (cell_or_null) {
        f->has_spatial = 1;
        memcpy(f->cell, cell_or_null, sizeof(f->cell));
    }
    f->valid_from = valid_from;
    f->valid_until = valid_until;
    if (out_id) *out_id = f->id;
    return KB_OK;
}

const KbFact* kb_world_fact(const KnowledgeBase* kb, uint32_t id) {
    if (!kb || id == 0) return NULL;
    for (size_t i = 0; i < kb->fact_count; i++)
        if (kb->facts[i].id == id) return &kb->facts[i];
    return NULL;
}

int kb_world_promote(KnowledgeBase* kb, uint32_t id, KbBasis basis) {
    if (!kb || basis <= KB_BASIS_NONE || basis > KB_BASIS_MEASUREMENT)
        return KB_ERR_INVALID;
    KbFact* f = (KbFact*)kb_world_fact(kb, id);
    if (!f) return KB_ERR_NOT_FOUND;
    if (f->status != KB_FACT_PROPOSED) return KB_ERR_STATE;
    f->status = KB_FACT_ACCEPTED;
    f->basis = basis;
    return KB_OK;
}

int kb_world_retract(KnowledgeBase* kb, uint32_t id) {
    if (!kb) return KB_ERR_INVALID;
    KbFact* f = (KbFact*)kb_world_fact(kb, id);
    if (!f) return KB_ERR_NOT_FOUND;
    if (f->status == KB_FACT_RETRACTED) return KB_ERR_STATE;
    f->status = KB_FACT_RETRACTED;
    return KB_OK;
}

static int status_ok(int status) {
    return status == 0 || (status >= KB_FACT_PROPOSED && status <= KB_FACT_RETRACTED);
}

int kb_world_query(const KnowledgeBase* kb, const char* subject,
                   const char* predicate, int status,
                   uint32_t* out_ids, size_t cap) {
    if (!kb || !status_ok(status)) return -1;
    if (cap > 0 && !out_ids) return -1;
    int total = 0;
    for (size_t i = 0; i < kb->fact_count; i++) {
        const KbFact* f = &kb->facts[i];
        if (subject && strcmp(f->subject, subject) != 0) continue;
        if (predicate && strcmp(f->predicate, predicate) != 0) continue;
        if (status && f->status != (KbFactStatus)status) continue;
        if (out_ids && (size_t)total < cap) out_ids[total] = f->id;
        total++;
    }
    return total;
}

int kb_world_query_box(const KnowledgeBase* kb, const int32_t lo[3],
                       const int32_t hi[3], int status,
                       uint32_t* out_ids, size_t cap) {
    if (!kb || !lo || !hi || !status_ok(status)) return -1;
    for (int a = 0; a < 3; a++) if (lo[a] > hi[a]) return -1;
    if (cap > 0 && !out_ids) return -1;
    int total = 0;
    for (size_t i = 0; i < kb->fact_count; i++) {
        const KbFact* f = &kb->facts[i];
        if (!f->has_spatial) continue;
        if (status && f->status != (KbFactStatus)status) continue;
        int inside = 1;
        for (int a = 0; a < 3; a++)
            if (f->cell[a] < lo[a] || f->cell[a] > hi[a]) inside = 0;
        if (!inside) continue;
        if (out_ids && (size_t)total < cap) out_ids[total] = f->id;
        total++;
    }
    return total;
}

int kb_world_query_at(const KnowledgeBase* kb, int64_t t, int status,
                      uint32_t* out_ids, size_t cap) {
    if (!kb || t < 0 || !status_ok(status)) return -1;
    if (cap > 0 && !out_ids) return -1;
    int total = 0;
    for (size_t i = 0; i < kb->fact_count; i++) {
        const KbFact* f = &kb->facts[i];
        if (status && f->status != (KbFactStatus)status) continue;
        if (f->valid_from != 0 && t < f->valid_from) continue;
        if (f->valid_until != 0 && t > f->valid_until) continue;
        if (out_ids && (size_t)total < cap) out_ids[total] = f->id;
        total++;
    }
    return total;
}

size_t kb_world_count_status(const KnowledgeBase* kb, KbFactStatus status) {
    if (!kb) return 0;
    size_t n = 0;
    for (size_t i = 0; i < kb->fact_count; i++)
        if (kb->facts[i].status == status) n++;
    return n;
}
