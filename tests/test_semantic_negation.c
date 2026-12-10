/* tests/test_semantic_negation.c — word-boundary, per-clause negation
 * in semantic_analyze (Milestone C, finding 6).
 *
 * Covers: "notable" does not negate; a "not" in one clause does not
 * negate an affirmed triple in another clause; a standalone "not" or
 * "never" negates only its own triple; has_negation summarizes whether
 * any triple was negated.
 *
 * Note: the extractor takes the last word before the pattern as the
 * subject, so "dogs do not cause floods" yields subject "not" and
 * "rain never causes floods" yields subject "never". That is a
 * pre-existing extraction quirk, out of scope for this fix; those cases
 * assert the negated flag, predicate, and object only.
 */
#include "semantic.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_notable_does_not_negate(void) {
    semantic_analysis a;
    semantic_analyze("the notable oak is a tree", &a);
    assert(a.triple_count == 1);
    assert(strcmp(a.triples[0].subject, "oak") == 0);
    assert(strcmp(a.triples[0].predicate, "is_a") == 0);
    assert(strcmp(a.triples[0].object, "tree") == 0);
    assert(a.triples[0].negated == 0);
    assert(a.has_negation == 0);
    printf("[semantic-negation] 'notable' does not negate\n");
}

static void test_negation_scoped_to_its_clause(void) {
    semantic_analysis a;
    semantic_analyze("rain causes wet-ground and snow is not a precipitation", &a);
    assert(a.triple_count == 2);
    assert(strcmp(a.triples[0].subject, "rain") == 0);
    assert(strcmp(a.triples[0].predicate, "causes") == 0);
    assert(strcmp(a.triples[0].object, "wet-ground") == 0);
    assert(a.triples[0].negated == 0);
    assert(strcmp(a.triples[1].subject, "snow") == 0);
    assert(strcmp(a.triples[1].predicate, "is_a") == 0);
    assert(strcmp(a.triples[1].object, "precipitation") == 0);
    assert(a.triples[1].negated == 1);
    assert(a.has_negation == 1);
    printf("[semantic-negation] negation scoped to its own clause\n");
}

static void test_standalone_not_and_never_negate(void) {
    semantic_analysis a;
    semantic_analyze("not all rain causes floods", &a);
    assert(a.triple_count == 1);
    assert(strcmp(a.triples[0].subject, "rain") == 0);
    assert(strcmp(a.triples[0].predicate, "causes") == 0);
    assert(strcmp(a.triples[0].object, "floods") == 0);
    assert(a.triples[0].negated == 1);
    assert(a.has_negation == 1);

    /* "do not" negates its own triple (subject is the trailing "not";
     * see the file header note). */
    semantic_analyze("dogs do not cause floods", &a);
    assert(a.triple_count == 1);
    assert(strcmp(a.triples[0].predicate, "causes") == 0);
    assert(strcmp(a.triples[0].object, "floods") == 0);
    assert(a.triples[0].negated == 1);
    assert(a.has_negation == 1);

    /* "never" negates its own triple (subject is the trailing "never";
     * see the file header note). */
    semantic_analyze("rain never causes floods", &a);
    assert(a.triple_count == 1);
    assert(strcmp(a.triples[0].predicate, "causes") == 0);
    assert(strcmp(a.triples[0].object, "floods") == 0);
    assert(a.triples[0].negated == 1);
    assert(a.has_negation == 1);

    /* A "not" after a comma belongs to the next clause and does not
     * negate the affirmed triple. */
    semantic_analyze("oak is a tree, dogs do not bark", &a);
    assert(a.triple_count == 1);
    assert(strcmp(a.triples[0].predicate, "is_a") == 0);
    assert(a.triples[0].negated == 0);
    assert(a.has_negation == 0);

    /* Plain affirmation stays affirmed. */
    semantic_analyze("rain causes wet-ground", &a);
    assert(a.triple_count == 1);
    assert(a.triples[0].negated == 0);
    assert(a.has_negation == 0);
    printf("[semantic-negation] standalone 'not' / 'never' negate; "
           "comma-bounded 'not' does not\n");
}

int main(void) {
    test_notable_does_not_negate();
    test_negation_scoped_to_its_clause();
    test_standalone_not_and_never_negate();
    printf("test_semantic_negation: PASS\n");
    return 0;
}
