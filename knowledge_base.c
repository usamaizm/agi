#include "knowledge_base.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#else
#include <io.h>
#endif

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

/* ---- world_model persistence (see knowledge_base.h) ----
 * Format v1, escaped TSV, one fact per line:
 *   # AGI-KB 1
 *   <next_fact_id>\t<fact_count>
 *   <id>\t<status>\t<basis>\t<confidence>\t<has_spatial>\t
 *     <cell0>\t<cell1>\t<cell2>\t<valid_from>\t<valid_until>\t
 *     <subject>\t<predicate>\t<object>\t<source>
 *   # END\t<fact_count>\t<fnv1a64-hex of every preceding byte>
 * Text fields escape backslash, tab, LF, and CR; any other control
 * character rejects on both save and load. */

#define KB_LINE_MAX 1024

static uint64_t kb_fnv1a(uint64_t hash, const char* data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        hash ^= (uint64_t)(unsigned char)data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int kb_text_persistable(const char* s) {
    if (!valid_text(s, KB_NAME_MAX)) return 0;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++)
        if (*p < 0x20 && *p != '\t' && *p != '\n' && *p != '\r') return 0;
    return 1;
}

static int kb_fact_consistent(const KbFact* f) {
    if (f->id == 0) return 0;
    if (f->status < KB_FACT_PROPOSED || f->status > KB_FACT_RETRACTED) return 0;
    if (f->basis < KB_BASIS_NONE || f->basis > KB_BASIS_MEASUREMENT) return 0;
    if (f->status == KB_FACT_ACCEPTED && f->basis == KB_BASIS_NONE) return 0;
    if (f->status == KB_FACT_PROPOSED && f->basis != KB_BASIS_NONE) return 0;
    if (!isfinite(f->confidence) || f->confidence < 0.0 || f->confidence > 1.0)
        return 0;
    if (f->has_spatial != 0 && f->has_spatial != 1) return 0;
    if (f->valid_from < 0 || f->valid_until < 0) return 0;
    if (f->valid_until != 0 && f->valid_from != 0 &&
        f->valid_until < f->valid_from) return 0;
    return kb_text_persistable(f->subject) &&
           kb_text_persistable(f->predicate) &&
           kb_text_persistable(f->object) &&
           kb_text_persistable(f->source);
}

/* Whole-store invariants the file must also satisfy: strictly
 * increasing ids, no duplicate live triple, next_fact_id ahead of
 * every id (0 only as the UINT32_MAX-exhausted sentinel). */
static int kb_world_consistent(const KnowledgeBase* kb) {
    if (kb->fact_count > KB_MAX_FACTS) return 0;
    uint32_t max_id = 0;
    for (size_t i = 0; i < kb->fact_count; i++) {
        const KbFact* f = &kb->facts[i];
        if (!kb_fact_consistent(f)) return 0;
        if (f->id <= max_id) return 0;
        max_id = f->id;
        if (f->status == KB_FACT_RETRACTED) continue;
        for (size_t j = 0; j < i; j++) {
            const KbFact* g = &kb->facts[j];
            if (g->status != KB_FACT_RETRACTED &&
                strcmp(g->subject, f->subject) == 0 &&
                strcmp(g->predicate, f->predicate) == 0 &&
                strcmp(g->object, f->object) == 0)
                return 0;
        }
    }
    if (kb->next_fact_id == 0) return max_id == UINT32_MAX;
    return kb->next_fact_id > max_id;
}

static int kb_escape(char* dst, size_t cap, const char* src) {
    size_t used = 0;
    for (const char* p = src; *p; p++) {
        const char* esc = NULL;
        if (*p == '\\') esc = "\\\\";
        else if (*p == '\t') esc = "\\t";
        else if (*p == '\n') esc = "\\n";
        else if (*p == '\r') esc = "\\r";
        size_t need = esc ? 2 : 1;
        if (used + need >= cap) return -1;
        if (esc) { dst[used++] = esc[0]; dst[used++] = esc[1]; }
        else dst[used++] = *p;
    }
    dst[used] = '\0';
    return 0;
}

static int kb_unescape(char* dst, size_t cap, const char* src) {
    size_t used = 0;
    for (const char* p = src; *p; p++) {
        char c = *p;
        if (c == '\\') {
            p++;
            if (*p == '\\') c = '\\';
            else if (*p == 't') c = '\t';
            else if (*p == 'n') c = '\n';
            else if (*p == 'r') c = '\r';
            else return -1;
        } else if ((unsigned char)c < 0x20) {
            return -1;
        }
        if (used + 1 >= cap) return -1;
        dst[used++] = c;
    }
    dst[used] = '\0';
    return used > 0 ? 0 : -1;
}

static int kb_write_line(FILE* f, uint64_t* hash, const char* line) {
    size_t len = strlen(line);
    if (fwrite(line, 1, len, f) != len) return -1;
    *hash = kb_fnv1a(*hash, line, len);
    return 0;
}

static int kb_sync_parent_dir(const char* path) {
#ifdef _WIN32
    (void)path;
    return 0; /* no directory-fsync equivalent; rename is the commit */
#else
    char dir[512];
    size_t len = strlen(path);
    if (len == 0 || len >= sizeof(dir)) return -1;
    memcpy(dir, path, len + 1);
    char* slash = strrchr(dir, '/');
    if (!slash) memcpy(dir, ".", 2);
    else if (slash == dir) slash[1] = '\0';
    else *slash = '\0';
    int fd = open(dir, O_RDONLY);
    if (fd < 0) return -1;
    int rc = fsync(fd) == 0 ? 0 : -1;
    if (close(fd) != 0) rc = -1;
    return rc;
#endif
}

int kb_world_save(const KnowledgeBase* kb, const char* path) {
    if (!kb || !path || !path[0]) return -1;
    if (!kb_world_consistent(kb)) return -1;
    size_t len = strlen(path);
    char* tmp = malloc(len + 5);
    if (!tmp) return -1;
    memcpy(tmp, path, len);
    memcpy(tmp + len, ".tmp", 5);
    int rc = -1;
    FILE* f = fopen(tmp, "w");
    if (f) {
        uint64_t hash = UINT64_C(1469598103934665603);
        char line[KB_LINE_MAX];
        int ok = kb_write_line(f, &hash, "# AGI-KB 1\n") == 0;
        if (ok) {
            snprintf(line, sizeof(line), "%lu\t%zu\n",
                     (unsigned long)kb->next_fact_id, kb->fact_count);
            ok = kb_write_line(f, &hash, line) == 0;
        }
        for (size_t i = 0; ok && i < kb->fact_count; i++) {
            const KbFact* fact = &kb->facts[i];
            char subject[KB_NAME_MAX * 2], predicate[KB_NAME_MAX * 2];
            char object[KB_NAME_MAX * 2], source[KB_NAME_MAX * 2];
            ok = kb_escape(subject, sizeof(subject), fact->subject) == 0 &&
                 kb_escape(predicate, sizeof(predicate), fact->predicate) == 0 &&
                 kb_escape(object, sizeof(object), fact->object) == 0 &&
                 kb_escape(source, sizeof(source), fact->source) == 0;
            if (!ok) break;
            int n = snprintf(line, sizeof(line),
                             "%lu\t%d\t%d\t%.17g\t%d\t%ld\t%ld\t%ld\t"
                             "%lld\t%lld\t%s\t%s\t%s\t%s\n",
                             (unsigned long)fact->id, (int)fact->status,
                             (int)fact->basis, fact->confidence,
                             fact->has_spatial,
                             (long)fact->cell[0], (long)fact->cell[1],
                             (long)fact->cell[2],
                             (long long)fact->valid_from,
                             (long long)fact->valid_until,
                             subject, predicate, object, source);
            ok = n > 0 && (size_t)n < sizeof(line) &&
                 kb_write_line(f, &hash, line) == 0;
        }
        if (ok) {
            snprintf(line, sizeof(line), "# END\t%zu\t%016llx\n",
                     kb->fact_count, (unsigned long long)hash);
            ok = fwrite(line, 1, strlen(line), f) == strlen(line);
        }
        if (ok && fflush(f) != 0) ok = 0;
#ifdef _WIN32
        if (ok && _commit(_fileno(f)) != 0) ok = 0;
#else
        if (ok && fsync(fileno(f)) != 0) ok = 0;
#endif
        if (fclose(f) != 0) ok = 0;
        if (ok && rename(tmp, path) == 0 && kb_sync_parent_dir(path) == 0)
            rc = 0;
        if (rc != 0) remove(tmp);
    }
    free(tmp);
    return rc;
}

/* Strict whole-field integer: optional '-', digits only, in range. */
static int kb_parse_i64(const char* s, int64_t lo, int64_t hi, int64_t* out) {
    if (!s || !s[0]) return -1;
    errno = 0;
    char* end = NULL;
    long long v = strtoll(s, &end, 10);
    if (errno != 0 || !end || *end != '\0' || end == s) return -1;
    if (v < (long long)lo || v > (long long)hi) return -1;
    *out = (int64_t)v;
    return 0;
}

static int kb_parse_confidence(const char* s, double* out) {
    if (!s || !s[0]) return -1;
    errno = 0;
    char* end = NULL;
    double v = strtod(s, &end);
    if (errno != 0 || !end || *end != '\0' || end == s) return -1;
    if (!isfinite(v) || v < 0.0 || v > 1.0) return -1;
    *out = v;
    return 0;
}

/* Read one '\n'-terminated line; -1 on EOF, overlong, or missing
 * terminator (truncation). Hashes the raw bytes when hash != NULL. */
static int kb_read_line(FILE* f, char* line, size_t cap, uint64_t* hash) {
    if (!fgets(line, (int)cap, f)) return -1;
    size_t len = strlen(line);
    if (len == 0 || line[len - 1] != '\n') return -1;
    if (hash) *hash = kb_fnv1a(*hash, line, len);
    line[len - 1] = '\0';
    if (len >= 2 && line[len - 2] == '\r') return -1;
    return 0;
}

/* Split into exactly want tab-separated fields, in place. */
static int kb_split(char* line, char** fields, int want) {
    int n = 0;
    char* p = line;
    for (;;) {
        if (n >= want) return -1;
        fields[n++] = p;
        char* tab = strchr(p, '\t');
        if (!tab) break;
        *tab = '\0';
        p = tab + 1;
    }
    return n == want ? 0 : -1;
}

int kb_world_load(KnowledgeBase* kb, const char* path) {
    if (!kb || !path || !path[0]) return -1;
    FILE* f = fopen(path, "r");
    if (!f) return errno == ENOENT ? 0 : -1;
    KnowledgeBase* cand = malloc(sizeof(*cand));
    if (!cand) { fclose(f); return -1; }
    *cand = *kb; /* preserve self_map/self_model; replace facts only */
    memset(cand->facts, 0, sizeof(cand->facts));
    cand->fact_count = 0;
    cand->next_fact_id = 1;

    uint64_t hash = UINT64_C(1469598103934665603);
    char line[KB_LINE_MAX];
    int ok = kb_read_line(f, line, sizeof(line), &hash) == 0 &&
             strcmp(line, "# AGI-KB 1") == 0;
    int64_t next_id = 0, count = 0;
    if (ok) {
        char* fields[2];
        ok = kb_read_line(f, line, sizeof(line), &hash) == 0 &&
             kb_split(line, fields, 2) == 0 &&
             kb_parse_i64(fields[0], 0, (int64_t)UINT32_MAX, &next_id) == 0 &&
             kb_parse_i64(fields[1], 0, KB_MAX_FACTS, &count) == 0;
    }
    for (int64_t i = 0; ok && i < count; i++) {
        char* fields[14];
        int64_t id = 0, status = 0, basis = 0, spatial = 0;
        int64_t cell[3] = {0, 0, 0}, valid_from = 0, valid_until = 0;
        double confidence = 0;
        ok = kb_read_line(f, line, sizeof(line), &hash) == 0 &&
             kb_split(line, fields, 14) == 0 &&
             kb_parse_i64(fields[0], 1, (int64_t)UINT32_MAX, &id) == 0 &&
             kb_parse_i64(fields[1], KB_FACT_PROPOSED, KB_FACT_RETRACTED,
                          &status) == 0 &&
             kb_parse_i64(fields[2], KB_BASIS_NONE, KB_BASIS_MEASUREMENT,
                          &basis) == 0 &&
             kb_parse_confidence(fields[3], &confidence) == 0 &&
             kb_parse_i64(fields[4], 0, 1, &spatial) == 0 &&
             kb_parse_i64(fields[5], INT32_MIN, INT32_MAX, &cell[0]) == 0 &&
             kb_parse_i64(fields[6], INT32_MIN, INT32_MAX, &cell[1]) == 0 &&
             kb_parse_i64(fields[7], INT32_MIN, INT32_MAX, &cell[2]) == 0 &&
             kb_parse_i64(fields[8], 0, INT64_MAX, &valid_from) == 0 &&
             kb_parse_i64(fields[9], 0, INT64_MAX, &valid_until) == 0;
        if (!ok) break;
        /* Stored record must itself be consistent before the
         * import downgrade below. */
        if ((status == KB_FACT_ACCEPTED && basis == KB_BASIS_NONE) ||
            (status == KB_FACT_PROPOSED && basis != KB_BASIS_NONE)) {
            ok = 0;
            break;
        }
        KbFact* fact = &cand->facts[cand->fact_count];
        memset(fact, 0, sizeof(*fact));
        fact->id = (uint32_t)id;
        /* Import discipline: ACCEPTED loads as PROPOSED, basis
         * cleared; RETRACTED stays retracted with its basis kept
         * as history. The file alone never promotes. */
        if (status == KB_FACT_RETRACTED) {
            fact->status = KB_FACT_RETRACTED;
            fact->basis = (KbBasis)basis;
        } else {
            fact->status = KB_FACT_PROPOSED;
            fact->basis = KB_BASIS_NONE;
        }
        fact->confidence = confidence;
        fact->has_spatial = (int)spatial;
        for (int a = 0; a < 3; a++) fact->cell[a] = (int32_t)cell[a];
        fact->valid_from = valid_from;
        fact->valid_until = valid_until;
        ok = kb_unescape(fact->subject, KB_NAME_MAX, fields[10]) == 0 &&
             kb_unescape(fact->predicate, KB_NAME_MAX, fields[11]) == 0 &&
             kb_unescape(fact->object, KB_NAME_MAX, fields[12]) == 0 &&
             kb_unescape(fact->source, KB_NAME_MAX, fields[13]) == 0;
        if (ok) cand->fact_count++;
    }
    if (ok) {
        cand->next_fact_id = (uint32_t)next_id;
        ok = kb_world_consistent(cand);
    }
    if (ok) {
        char* fields[3];
        int64_t end_count = 0;
        ok = kb_read_line(f, line, sizeof(line), NULL) == 0 &&
             kb_split(line, fields, 3) == 0 &&
             strcmp(fields[0], "# END") == 0 &&
             kb_parse_i64(fields[1], 0, KB_MAX_FACTS, &end_count) == 0 &&
             end_count == count;
        if (ok) {
            char expect[17];
            snprintf(expect, sizeof(expect), "%016llx",
                     (unsigned long long)hash);
            ok = strcmp(fields[2], expect) == 0;
        }
        /* No trailing data after the end marker. */
        if (ok && fgetc(f) != EOF) ok = 0;
        if (ok && ferror(f)) ok = 0;
    }
    fclose(f);
    if (!ok) { free(cand); return -1; }
    *kb = *cand;
    free(cand);
    return 1;
}
