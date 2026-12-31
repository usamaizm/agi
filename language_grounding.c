#include "language_grounding.h"

#include <string.h>

static bool is_edge_punct(char c)
{
    return c == '.' || c == ',' || c == '!' || c == '?' || c == ';' ||
           c == ':' || c == '"' || c == '\'' || c == '(' || c == ')' ||
           c == '[' || c == ']' || c == '{' || c == '}';
}

int lg_normalize(const char* surface, char* out, size_t out_size)
{
    if (!surface || !out || out_size == 0) return LG_ERR_INVALID;
    char buf[LG_SURFACE_MAX];
    size_t n = 0;
    bool pending_space = false;
    for (const char* p = surface; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c >= 0x80 || (c < 0x20 && c != '\t')) return LG_ERR_INVALID;
        if (c == ' ' || c == '\t') {
            if (n > 0) pending_space = true;
            continue;
        }
        if (pending_space) {
            if (n + 1 >= sizeof(buf)) return LG_ERR_INVALID;
            buf[n++] = ' ';
            pending_space = false;
        }
        if (n + 1 >= sizeof(buf)) return LG_ERR_INVALID;
        buf[n++] = (char)(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    }
    /* Strip edge punctuation (and spaces it exposes) from both ends. */
    size_t start = 0;
    while (start < n && (is_edge_punct(buf[start]) || buf[start] == ' '))
        start++;
    while (n > start && (is_edge_punct(buf[n - 1]) || buf[n - 1] == ' '))
        n--;
    if (n <= start) return LG_ERR_INVALID;
    size_t len = n - start;
    if (len + 1 > out_size) return LG_ERR_INVALID;
    memcpy(out, buf + start, len);
    out[len] = '\0';
    return LG_OK;
}

static bool valid_referent(const char* r)
{
    if (!r || !*r) return false;
    size_t len = strlen(r);
    if (len >= LG_REFERENT_MAX) return false;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)r[i];
        if (c >= 0x80 || c < 0x20) return false;
    }
    return true;
}

static bool valid_evidence(LgEvidence e)
{
    unsigned v = (unsigned)e;
    return v != 0 && (v & (v - 1)) == 0 && v <= (unsigned)LG_EVIDENCE_SELF;
}

static unsigned evidence_classes(unsigned mask)
{
    unsigned n = 0;
    while (mask) {
        n += mask & 1u;
        mask >>= 1;
    }
    return n;
}

static LgBindingStatus entry_status(const LgEntry* e)
{
    if (e->retracted) return LG_RETRACTED;
    if (evidence_classes(e->evidence) >= 2 && e->successes >= e->failures)
        return LG_GROUNDED;
    return LG_PROPOSED;
}

void lg_init(LanguageGrounding* lg)
{
    if (lg) memset(lg, 0, sizeof(*lg));
}

static LgEntry* find_entry(LanguageGrounding* lg, const char* surface_norm,
                           const char* referent)
{
    for (size_t i = 0; i < lg->count; i++) {
        if (strcmp(lg->entries[i].surface, surface_norm) == 0 &&
            strcmp(lg->entries[i].referent, referent) == 0)
            return &lg->entries[i];
    }
    return NULL;
}

int lg_teach(LanguageGrounding* lg, const char* surface,
             const char* referent, LgKind kind, LgEvidence evidence,
             const char* const* tags, size_t tag_count)
{
    if (!lg || !valid_referent(referent) || kind < 0 || kind >= LG_KIND_COUNT ||
        !valid_evidence(evidence) || tag_count > LG_MAX_TAGS ||
        (tag_count > 0 && !tags))
        return LG_ERR_INVALID;
    char norm[LG_SURFACE_MAX];
    if (lg_normalize(surface, norm, sizeof(norm)) != LG_OK)
        return LG_ERR_INVALID;
    char norm_tags[LG_MAX_TAGS][LG_TAG_MAX];
    for (size_t i = 0; i < tag_count; i++) {
        if (lg_normalize(tags[i], norm_tags[i], LG_TAG_MAX) != LG_OK)
            return LG_ERR_INVALID;
        for (size_t j = 0; j < i; j++)
            if (strcmp(norm_tags[i], norm_tags[j]) == 0)
                return LG_ERR_INVALID; /* duplicate tag */
    }
    LgEntry* existing = find_entry(lg, norm, referent);
    if (existing) {
        if (existing->retracted) return LG_ERR_RETRACTED;
        if (existing->kind != kind) return LG_ERR_CONFLICT;
        return LG_ERR_DUPLICATE;
    }
    if (lg->count >= LG_MAX_ENTRIES) return LG_ERR_FULL;
    LgEntry* e = &lg->entries[lg->count++];
    memset(e, 0, sizeof(*e));
    memcpy(e->surface, norm, strlen(norm) + 1);
    memcpy(e->referent, referent, strlen(referent) + 1);
    e->kind = kind;
    e->evidence = (unsigned)evidence;
    e->tag_count = tag_count;
    for (size_t i = 0; i < tag_count; i++)
        memcpy(e->tags[i], norm_tags[i], strlen(norm_tags[i]) + 1);
    return LG_OK;
}

static int lookup(LanguageGrounding* lg, const char* surface,
                  const char* referent, LgEntry** out)
{
    if (!lg || !valid_referent(referent)) return LG_ERR_INVALID;
    char norm[LG_SURFACE_MAX];
    if (lg_normalize(surface, norm, sizeof(norm)) != LG_OK)
        return LG_ERR_INVALID;
    LgEntry* e = find_entry(lg, norm, referent);
    if (!e) return LG_ERR_NOT_FOUND;
    if (e->retracted) return LG_ERR_RETRACTED;
    *out = e;
    return LG_OK;
}

int lg_add_evidence(LanguageGrounding* lg, const char* surface,
                    const char* referent, LgEvidence evidence)
{
    if (!valid_evidence(evidence)) return LG_ERR_INVALID;
    LgEntry* e = NULL;
    int rc = lookup(lg, surface, referent, &e);
    if (rc != LG_OK) return rc;
    e->evidence |= (unsigned)evidence;
    return LG_OK;
}

int lg_record_outcome(LanguageGrounding* lg, const char* surface,
                      const char* referent, bool success)
{
    LgEntry* e = NULL;
    int rc = lookup(lg, surface, referent, &e);
    if (rc != LG_OK) return rc;
    if (success) {
        e->successes++;
        e->evidence |= (unsigned)LG_EVIDENCE_OPERATIONAL;
    } else {
        e->failures++;
    }
    return LG_OK;
}

int lg_retract(LanguageGrounding* lg, const char* surface,
               const char* referent)
{
    LgEntry* e = NULL;
    int rc = lookup(lg, surface, referent, &e);
    if (rc != LG_OK) return rc;
    e->retracted = true;
    return LG_OK;
}

int lg_status(const LanguageGrounding* lg, const char* surface,
              const char* referent, LgBindingStatus* out)
{
    if (!lg || !out || !valid_referent(referent)) return LG_ERR_INVALID;
    char norm[LG_SURFACE_MAX];
    if (lg_normalize(surface, norm, sizeof(norm)) != LG_OK)
        return LG_ERR_INVALID;
    for (size_t i = 0; i < lg->count; i++) {
        const LgEntry* e = &lg->entries[i];
        if (strcmp(e->surface, norm) == 0 &&
            strcmp(e->referent, referent) == 0) {
            *out = entry_status(e);
            return LG_OK;
        }
    }
    return LG_ERR_NOT_FOUND;
}

static int normalize_context(const char* const* tags, size_t count,
                             char norm[][LG_TAG_MAX])
{
    if (count > LG_MAX_TAGS || (count > 0 && !tags)) return LG_ERR_INVALID;
    for (size_t i = 0; i < count; i++)
        if (lg_normalize(tags[i], norm[i], LG_TAG_MAX) != LG_OK)
            return LG_ERR_INVALID;
    return LG_OK;
}

static size_t tag_overlap(const LgEntry* e, char norm[][LG_TAG_MAX],
                          size_t count)
{
    size_t score = 0;
    for (size_t i = 0; i < count; i++)
        for (size_t j = 0; j < e->tag_count; j++)
            if (strcmp(norm[i], e->tags[j]) == 0) score++;
    return score;
}

/* Resolve a normalized surface; accounting only when count_it. */
static int resolve_norm(LanguageGrounding* lg, const char* norm,
                        char ctx[][LG_TAG_MAX], size_t ctx_count,
                        LgResolution* out, bool count_it)
{
    memset(out, 0, sizeof(*out));
    memcpy(out->surface, norm, strlen(norm) + 1);
    const LgEntry* best = NULL;
    size_t candidates = 0;
    size_t best_score = 0;
    bool tied = false;
    for (size_t i = 0; i < lg->count; i++) {
        const LgEntry* e = &lg->entries[i];
        if (e->retracted || strcmp(e->surface, norm) != 0) continue;
        candidates++;
        size_t score = tag_overlap(e, ctx, ctx_count);
        if (!best || score > best_score) {
            best = e;
            best_score = score;
            tied = false;
        } else if (score == best_score) {
            tied = true;
        }
    }
    out->candidates = candidates;
    if (count_it) lg->queries++;
    if (candidates == 0) {
        if (count_it) lg->unknown++;
        return LG_UNKNOWN;
    }
    /* One candidate always resolves. Several need a unique, non-zero
     * context winner; otherwise abstain instead of guessing. */
    if (candidates > 1 && (tied || best_score == 0)) {
        if (count_it) lg->ambiguous++;
        return LG_AMBIGUOUS;
    }
    memcpy(out->referent, best->referent, strlen(best->referent) + 1);
    out->kind = best->kind;
    out->status = entry_status(best);
    if (count_it) lg->resolved++;
    return LG_OK;
}

int lg_resolve(LanguageGrounding* lg, const char* surface,
               const char* const* context_tags, size_t context_count,
               LgResolution* out)
{
    if (!lg || !out) return LG_ERR_INVALID;
    char norm[LG_SURFACE_MAX];
    if (lg_normalize(surface, norm, sizeof(norm)) != LG_OK)
        return LG_ERR_INVALID;
    char ctx[LG_MAX_TAGS][LG_TAG_MAX];
    if (normalize_context(context_tags, context_count, ctx) != LG_OK)
        return LG_ERR_INVALID;
    return resolve_norm(lg, norm, ctx, context_count, out, true);
}

int lg_ground_phrase(LanguageGrounding* lg, const char* text,
                     const char* const* context_tags, size_t context_count,
                     LgPhrase* out)
{
    if (!lg || !text || !out) return LG_ERR_INVALID;
    char ctx[LG_MAX_TAGS][LG_TAG_MAX];
    if (normalize_context(context_tags, context_count, ctx) != LG_OK)
        return LG_ERR_INVALID;
    /* Tokenize on whitespace; each token normalized (punctuation
     * stripped). A token that normalizes to nothing (pure
     * punctuation) is invalid input, not silently dropped. */
    char tokens[LG_MAX_TOKENS][LG_SURFACE_MAX];
    size_t token_count = 0;
    const char* p = text;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        const char* start = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        size_t len = (size_t)(p - start);
        if (len >= LG_SURFACE_MAX || token_count >= LG_MAX_TOKENS)
            return LG_ERR_INVALID;
        char raw[LG_SURFACE_MAX];
        memcpy(raw, start, len);
        raw[len] = '\0';
        if (lg_normalize(raw, tokens[token_count], LG_SURFACE_MAX) != LG_OK)
            return LG_ERR_INVALID;
        token_count++;
    }
    if (token_count == 0) return LG_ERR_INVALID;

    LgPhrase result;
    memset(&result, 0, sizeof(result));
    size_t i = 0;
    while (i < token_count) {
        /* Greedy longest match over live bindings. */
        size_t max_words = token_count - i;
        if (max_words > LG_MAX_PHRASE_WORDS) max_words = LG_MAX_PHRASE_WORDS;
        bool matched = false;
        for (size_t words = max_words; words >= 1; words--) {
            char form[LG_SURFACE_MAX];
            size_t n = 0;
            bool fits = true;
            for (size_t w = 0; w < words; w++) {
                size_t tl = strlen(tokens[i + w]);
                if (n + tl + 2 > sizeof(form)) { fits = false; break; }
                if (w) form[n++] = ' ';
                memcpy(form + n, tokens[i + w], tl);
                n += tl;
            }
            if (!fits) continue;
            form[n] = '\0';
            bool exists = false;
            for (size_t k = 0; k < lg->count; k++) {
                if (!lg->entries[k].retracted &&
                    strcmp(lg->entries[k].surface, form) == 0) {
                    exists = true;
                    break;
                }
            }
            if (!exists) continue;
            LgResolution* item = &result.items[result.count++];
            int rc = resolve_norm(lg, form, ctx, context_count, item, false);
            if (rc == LG_OK) {
                if (item->status == LG_GROUNDED) result.grounded++;
                else result.proposed++;
            } else {
                result.ambiguous++;
            }
            i += words;
            matched = true;
            break;
        }
        if (!matched) {
            LgResolution* item = &result.items[result.count++];
            memset(item, 0, sizeof(*item));
            memcpy(item->surface, tokens[i], strlen(tokens[i]) + 1);
            result.unknown++;
            i++;
        }
    }
    *out = result;
    return LG_OK;
}

int lg_synonym_count(const LanguageGrounding* lg, const char* referent,
                     size_t* out_count)
{
    if (!lg || !out_count || !valid_referent(referent))
        return LG_ERR_INVALID;
    size_t n = 0;
    for (size_t i = 0; i < lg->count; i++)
        if (!lg->entries[i].retracted &&
            strcmp(lg->entries[i].referent, referent) == 0)
            n++;
    *out_count = n;
    return LG_OK;
}
