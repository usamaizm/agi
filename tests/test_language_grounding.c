#include "language_grounding.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static LanguageGrounding lg;
static LgResolution res;
static LgBindingStatus st;

int main(void)
{
    /* Normalization: case, whitespace, edge punctuation. */
    char norm[LG_SURFACE_MAX];
    assert(lg_normalize("  Hello,   WORLD! ", norm, sizeof(norm)) == LG_OK);
    assert(strcmp(norm, "hello,   world") != 0); /* interior kept as-is */
    assert(strcmp(norm, "hello, world") == 0);
    assert(lg_normalize("   ", norm, sizeof(norm)) == LG_ERR_INVALID);
    assert(lg_normalize("...", norm, sizeof(norm)) == LG_ERR_INVALID);
    assert(lg_normalize(NULL, norm, sizeof(norm)) == LG_ERR_INVALID);

    lg_init(&lg);

    /* Teach enters PROPOSED on one evidence class. */
    const char* river_tags[] = {"river", "water"};
    const char* money_tags[] = {"money", "finance"};
    assert(lg_teach(&lg, "Bank", "place:riverbank", LG_KIND_PLACE,
                    LG_EVIDENCE_DEFINITIONAL, river_tags, 2) == LG_OK);
    assert(lg_status(&lg, "bank", "place:riverbank", &st) == LG_OK);
    assert(st == LG_PROPOSED);

    /* Duplicate, conflict, and bad inputs fail closed. */
    assert(lg_teach(&lg, "bank", "place:riverbank", LG_KIND_PLACE,
                    LG_EVIDENCE_OSTENSIVE, NULL, 0) == LG_ERR_DUPLICATE);
    assert(lg_teach(&lg, "bank", "place:riverbank", LG_KIND_OBJECT,
                    LG_EVIDENCE_OSTENSIVE, NULL, 0) == LG_ERR_CONFLICT);
    assert(lg_teach(&lg, "", "x", LG_KIND_CONCEPT,
                    LG_EVIDENCE_DEFINITIONAL, NULL, 0) == LG_ERR_INVALID);
    assert(lg_teach(&lg, "x", "", LG_KIND_CONCEPT,
                    LG_EVIDENCE_DEFINITIONAL, NULL, 0) == LG_ERR_INVALID);
    assert(lg_teach(&lg, "x", "y", LG_KIND_CONCEPT,
                    (LgEvidence)(LG_EVIDENCE_DEFINITIONAL |
                                 LG_EVIDENCE_OSTENSIVE),
                    NULL, 0) == LG_ERR_INVALID); /* one class at a time */
    assert(lg.count == 1);

    /* Repeating one class never grounds; a second class does. */
    assert(lg_add_evidence(&lg, "bank", "place:riverbank",
                           LG_EVIDENCE_DEFINITIONAL) == LG_OK);
    assert(lg_status(&lg, "bank", "place:riverbank", &st) == LG_OK);
    assert(st == LG_PROPOSED);
    assert(lg_add_evidence(&lg, "bank", "place:riverbank",
                           LG_EVIDENCE_OSTENSIVE) == LG_OK);
    assert(lg_status(&lg, "bank", "place:riverbank", &st) == LG_OK);
    assert(st == LG_GROUNDED);
    assert(lg_add_evidence(&lg, "bank", "place:nope",
                           LG_EVIDENCE_OSTENSIVE) == LG_ERR_NOT_FOUND);

    /* Homonym: abstain without context, resolve with unique context. */
    assert(lg_teach(&lg, "bank", "concept:financial_bank", LG_KIND_CONCEPT,
                    LG_EVIDENCE_DEFINITIONAL, money_tags, 2) == LG_OK);
    assert(lg_resolve(&lg, "BANK!", NULL, 0, &res) == LG_AMBIGUOUS);
    assert(res.candidates == 2 && res.referent[0] == '\0');
    const char* ctx_river[] = {"water"};
    assert(lg_resolve(&lg, "bank", ctx_river, 1, &res) == LG_OK);
    assert(strcmp(res.referent, "place:riverbank") == 0);
    assert(res.status == LG_GROUNDED && res.kind == LG_KIND_PLACE);
    const char* ctx_both[] = {"water", "money"};
    assert(lg_resolve(&lg, "bank", ctx_both, 2, &res) == LG_AMBIGUOUS);
    const char* ctx_none[] = {"desert"};
    assert(lg_resolve(&lg, "bank", ctx_none, 1, &res) == LG_AMBIGUOUS);

    /* Unknown abstains; nothing invented. */
    assert(lg_resolve(&lg, "zebra", NULL, 0, &res) == LG_UNKNOWN);
    assert(res.candidates == 0 && res.referent[0] == '\0');

    /* Accounting invariant. */
    assert(lg.queries == lg.resolved + lg.ambiguous + lg.unknown);
    assert(lg.resolved == 1 && lg.ambiguous == 3 && lg.unknown == 1);

    /* Failed uses demote; successes restore. */
    assert(lg_record_outcome(&lg, "bank", "place:riverbank", false) == LG_OK);
    assert(lg_status(&lg, "bank", "place:riverbank", &st) == LG_OK);
    assert(st == LG_PROPOSED); /* failures 1 > successes 0 */
    assert(lg_record_outcome(&lg, "bank", "place:riverbank", true) == LG_OK);
    assert(lg_status(&lg, "bank", "place:riverbank", &st) == LG_OK);
    assert(st == LG_GROUNDED);

    /* Synonyms and multiword forms; phrase longest match. */
    assert(lg_teach(&lg, "river bank", "place:riverbank", LG_KIND_PLACE,
                    LG_EVIDENCE_CONTEXTUAL, river_tags, 2) == LG_OK);
    assert(lg_teach(&lg, "shore", "place:riverbank", LG_KIND_PLACE,
                    LG_EVIDENCE_DEFINITIONAL, NULL, 0) == LG_OK);
    size_t syn = 0;
    assert(lg_synonym_count(&lg, "place:riverbank", &syn) == LG_OK);
    assert(syn == 3);

    LgPhrase phrase;
    assert(lg_ground_phrase(&lg, "the river bank shore zebra", NULL, 0,
                            &phrase) == LG_OK);
    /* "the" unknown, "river bank" longest match (not "bank" alone),
     * "shore" proposed, "zebra" unknown: nothing skipped. */
    assert(phrase.count == 4);
    assert(phrase.unknown == 2 && phrase.proposed == 2);
    assert(phrase.grounded == 0 && phrase.ambiguous == 0);
    assert(strcmp(phrase.items[1].surface, "river bank") == 0);
    assert(strcmp(phrase.items[1].referent, "place:riverbank") == 0);
    assert(strcmp(phrase.items[3].surface, "zebra") == 0);
    assert(phrase.items[3].referent[0] == '\0');

    /* Ambiguous form inside a phrase is counted, not guessed. */
    assert(lg_ground_phrase(&lg, "bank", NULL, 0, &phrase) == LG_OK);
    assert(phrase.count == 1 && phrase.ambiguous == 1);
    assert(lg_ground_phrase(&lg, "bank", ctx_river, 1, &phrase) == LG_OK);
    assert(phrase.grounded == 1 && phrase.ambiguous == 0);

    /* Invalid phrases leave output untouched. */
    LgPhrase sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    LgPhrase copy = sentinel;
    assert(lg_ground_phrase(&lg, "   ", NULL, 0, &copy) == LG_ERR_INVALID);
    assert(memcmp(&copy, &sentinel, sizeof(copy)) == 0);
    assert(lg_ground_phrase(&lg, "hello ...", NULL, 0, &copy) ==
           LG_ERR_INVALID);

    /* Retraction retained; re-teach does not un-retract. */
    assert(lg_retract(&lg, "shore", "place:riverbank") == LG_OK);
    assert(lg_status(&lg, "shore", "place:riverbank", &st) == LG_OK);
    assert(st == LG_RETRACTED);
    assert(lg_resolve(&lg, "shore", NULL, 0, &res) == LG_UNKNOWN);
    assert(lg_teach(&lg, "shore", "place:riverbank", LG_KIND_PLACE,
                    LG_EVIDENCE_DEFINITIONAL, NULL, 0) == LG_ERR_RETRACTED);
    assert(lg_add_evidence(&lg, "shore", "place:riverbank",
                           LG_EVIDENCE_OSTENSIVE) == LG_ERR_RETRACTED);
    assert(lg_synonym_count(&lg, "place:riverbank", &syn) == LG_OK);
    assert(syn == 2);
    assert(lg.queries == lg.resolved + lg.ambiguous + lg.unknown);

    printf("test_language_grounding: OK\n");
    return 0;
}
