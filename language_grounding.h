#ifndef LANGUAGE_GROUNDING_H
#define LANGUAGE_GROUNDING_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Language grounding: binding surface forms (words and short phrases)
 * to referents (concepts, modules, capabilities, places, objects,
 * actions) in the rest of the system.
 *
 * A binding is a claim, so it follows the same epistemic rule as the
 * knowledge graph: a taught or observed binding enters as PROPOSED
 * and is never grounded on one signal alone. GROUNDED requires at
 * least two independent evidence classes (e.g. a definition plus a
 * successful operational use, or ostensive pointing plus cross-modal
 * corroboration); repeating one class never counts twice. Failed
 * uses demote a grounded binding back to PROPOSED until successes
 * again at least match failures. Retraction is retained: a retracted
 * binding is excluded from resolution and re-teaching it does not
 * un-retract it.
 *
 * Resolution fails closed and abstains rather than guessing:
 * an unknown surface form resolves to nothing (never an invented
 * referent), and a homonym (one surface, several referents) is
 * AMBIGUOUS unless caller-supplied context tags match exactly one
 * candidate best. Synonyms (several surfaces, one referent) are
 * ordinary. Phrase grounding is greedy longest-match over taught
 * forms; unknown tokens are reported, never silently skipped.
 *
 * Infrastructure beside platonic/node_bus/knowledge_base, not a
 * registered module; no production caller yet. This governs what a
 * word refers to; it promotes no knowledge-graph assertion.
 */

#define LG_MAX_ENTRIES 512
#define LG_SURFACE_MAX 64
#define LG_REFERENT_MAX 64
#define LG_TAG_MAX 32
#define LG_MAX_TAGS 4
#define LG_MAX_PHRASE_WORDS 4
#define LG_MAX_TOKENS 64

typedef enum {
    LG_OK = 0,
    LG_ERR_INVALID = -1,   /* NULL, empty/oversize/non-ASCII input */
    LG_ERR_NOT_FOUND = -2, /* no such binding */
    LG_ERR_DUPLICATE = -3, /* same surface+referent already taught */
    LG_ERR_CONFLICT = -4,  /* same binding, conflicting kind */
    LG_ERR_FULL = -5,      /* lexicon at capacity */
    LG_ERR_RETRACTED = -6, /* binding retracted; stays retracted */
    LG_UNKNOWN = 1,        /* resolution abstained: unknown surface */
    LG_AMBIGUOUS = 2       /* resolution abstained: homonym */
} LgStatus;

typedef enum {
    LG_KIND_CONCEPT = 0,
    LG_KIND_MODULE,
    LG_KIND_CAPABILITY,
    LG_KIND_PLACE,
    LG_KIND_OBJECT,
    LG_KIND_ACTION,
    LG_KIND_COUNT
} LgKind;

/* Independent evidence classes; GROUNDED needs >= 2 distinct bits. */
typedef enum {
    LG_EVIDENCE_DEFINITIONAL = 1u << 0, /* taught definition */
    LG_EVIDENCE_OSTENSIVE = 1u << 1,    /* pointing / sensor presence */
    LG_EVIDENCE_CONTEXTUAL = 1u << 2,   /* co-occurrence in context */
    LG_EVIDENCE_OPERATIONAL = 1u << 3,  /* successful use in action */
    LG_EVIDENCE_CROSS_MODAL = 1u << 4,  /* second modality agrees */
    LG_EVIDENCE_SELF = 1u << 5          /* self_map/self_model entry */
} LgEvidence;

typedef enum {
    LG_PROPOSED = 0,
    LG_GROUNDED,
    LG_RETRACTED
} LgBindingStatus;

typedef struct {
    char surface[LG_SURFACE_MAX];   /* normalized */
    char referent[LG_REFERENT_MAX];
    LgKind kind;
    unsigned evidence;              /* LgEvidence bitmask */
    unsigned successes;
    unsigned failures;
    bool retracted;
    char tags[LG_MAX_TAGS][LG_TAG_MAX]; /* context tags, normalized */
    size_t tag_count;
} LgEntry;

typedef struct {
    LgEntry entries[LG_MAX_ENTRIES];
    size_t count;
    /* Single-surface resolution accounting; invariant:
     * queries == resolved + ambiguous + unknown. */
    unsigned long queries;
    unsigned long resolved;
    unsigned long ambiguous;
    unsigned long unknown;
} LanguageGrounding;

typedef struct {
    char surface[LG_SURFACE_MAX];
    char referent[LG_REFERENT_MAX]; /* empty when abstained */
    LgKind kind;
    LgBindingStatus status;         /* meaningful only when resolved */
    size_t candidates;              /* live candidates considered */
} LgResolution;

typedef struct {
    LgResolution items[LG_MAX_TOKENS];
    size_t count;        /* matched forms + unknown tokens */
    size_t grounded;     /* items resolved to a GROUNDED binding */
    size_t proposed;     /* items resolved to a PROPOSED binding */
    size_t unknown;      /* tokens with no binding; never skipped */
    size_t ambiguous;    /* forms abstained as homonyms */
} LgPhrase;

void lg_init(LanguageGrounding* lg);

/*
 * Teach a binding. It enters PROPOSED with the single evidence class
 * given (exactly one LgEvidence bit). Surface is normalized
 * (ASCII lowercase, whitespace collapsed, edge punctuation stripped);
 * referent and tags are stored as given (tags normalized like
 * surfaces). Duplicate surface+referent is rejected; the same pair
 * with a different kind is a conflict; re-teaching a retracted pair
 * is rejected and leaves it retracted. State untouched on failure.
 */
int lg_teach(LanguageGrounding* lg, const char* surface,
             const char* referent, LgKind kind, LgEvidence evidence,
             const char* const* tags, size_t tag_count);

/* Add one independent evidence class to an existing binding.
 * Repeating a class already present is a no-op success. */
int lg_add_evidence(LanguageGrounding* lg, const char* surface,
                    const char* referent, LgEvidence evidence);

/* Record a use outcome. Success also adds OPERATIONAL evidence.
 * Failures exceeding successes demote GROUNDED to PROPOSED. */
int lg_record_outcome(LanguageGrounding* lg, const char* surface,
                      const char* referent, bool success);

/* Retract a binding; retained and excluded from resolution. */
int lg_retract(LanguageGrounding* lg, const char* surface,
               const char* referent);

/* Status of one binding, or LG_ERR_NOT_FOUND. */
int lg_status(const LanguageGrounding* lg, const char* surface,
              const char* referent, LgBindingStatus* out);

/*
 * Resolve one surface form. Returns LG_OK with *out filled,
 * LG_UNKNOWN / LG_AMBIGUOUS on abstention (*out still filled with
 * surface and candidate count, referent empty), or a negative error
 * with *out untouched. Context tags (may be NULL/0) disambiguate a
 * homonym only when exactly one candidate has the strictly best
 * tag overlap and that overlap is non-zero.
 */
int lg_resolve(LanguageGrounding* lg, const char* surface,
               const char* const* context_tags, size_t context_count,
               LgResolution* out);

/*
 * Ground a phrase by greedy longest match (up to LG_MAX_PHRASE_WORDS
 * words per form) over live bindings. Unknown tokens and ambiguous
 * forms are items in the result, counted, never skipped or guessed.
 * Returns LG_OK, or a negative error with *out untouched.
 */
int lg_ground_phrase(LanguageGrounding* lg, const char* text,
                     const char* const* context_tags, size_t context_count,
                     LgPhrase* out);

/* Count live (non-retracted) surfaces bound to a referent: synonyms. */
int lg_synonym_count(const LanguageGrounding* lg, const char* referent,
                     size_t* out_count);

/* Normalize a surface form into out (LG_SURFACE_MAX bytes).
 * Returns LG_OK or LG_ERR_INVALID with out untouched. */
int lg_normalize(const char* surface, char* out, size_t out_size);

#endif
