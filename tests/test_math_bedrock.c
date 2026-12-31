#include "math_bedrock.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, msg)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            printf("FAIL: %s (line %d)\n", msg, __LINE__); \
            failures++;                                   \
        }                                                 \
    } while (0)

static MathRational rat(int64_t n, int64_t d) {
    MathRational r = {0, 1};
    if (math_rational_make(n, d, &r) != MATH_BEDROCK_OK) {
        printf("FAIL: rat(%lld,%lld) rejected\n", (long long)n,
               (long long)d);
        failures++;
    }
    return r;
}

static void test_rational(void) {
    MathRational r;
    CHECK(math_rational_make(6, -8, &r) == MATH_BEDROCK_OK && r.num == -3 &&
              r.den == 4,
          "normalize sign and gcd");
    CHECK(math_rational_make(0, -99, &r) == MATH_BEDROCK_OK && r.num == 0 &&
              r.den == 1,
          "zero is 0/1");
    r.num = 7; r.den = 9;
    CHECK(math_rational_make(1, 0, &r) == MATH_BEDROCK_ERR_INVALID &&
              r.num == 7 && r.den == 9,
          "zero denominator rejected, out untouched");
    CHECK(math_rational_make(INT64_MIN, 1, &r) == MATH_BEDROCK_ERR_INVALID,
          "INT64_MIN rejected");

    /* 1/3 + 1/6 = 1/2 exactly (the float failure case, exact here). */
    CHECK(math_rational_add(rat(1, 3), rat(1, 6), &r) == MATH_BEDROCK_OK &&
              r.num == 1 && r.den == 2,
          "1/3+1/6=1/2");
    CHECK(math_rational_sub(rat(1, 2), rat(3, 2), &r) == MATH_BEDROCK_OK &&
              r.num == -1 && r.den == 1,
          "1/2-3/2=-1");
    CHECK(math_rational_mul(rat(2, 3), rat(9, 4), &r) == MATH_BEDROCK_OK &&
              r.num == 3 && r.den == 2,
          "2/3*9/4=3/2 cross-cancelled");
    CHECK(math_rational_div(rat(2, 3), rat(-4, 9), &r) == MATH_BEDROCK_OK &&
              r.num == -3 && r.den == 2,
          "(2/3)/(-4/9)=-3/2");
    CHECK(math_rational_div(rat(1, 2), rat(0, 1), &r) ==
              MATH_BEDROCK_ERR_INVALID,
          "division by zero rejected");
    CHECK(math_rational_neg(rat(-5, 7), &r) == MATH_BEDROCK_OK &&
              r.num == 5 && r.den == 7,
          "neg");

    /* Unnormalized input is rejected, never silently trusted. */
    MathRational bad = {2, 4};
    CHECK(math_rational_add(bad, rat(1, 2), &r) == MATH_BEDROCK_ERR_INVALID,
          "unnormalized input rejected");
    MathRational bad_den = {1, -2};
    CHECK(math_rational_mul(bad_den, rat(1, 2), &r) ==
              MATH_BEDROCK_ERR_INVALID,
          "negative denominator input rejected");

    /* Overflow fails closed with out untouched. */
    r.num = 7; r.den = 9;
    CHECK(math_rational_mul(rat(INT64_MAX, 1), rat(2, 1), &r) ==
                  MATH_BEDROCK_ERR_OVERFLOW &&
              r.num == 7 && r.den == 9,
          "mul overflow, out untouched");
    CHECK(math_rational_add(rat(INT64_MAX, 1), rat(1, 1), &r) ==
              MATH_BEDROCK_ERR_OVERFLOW,
          "add overflow");
    /* Cross-cancellation rescues a representable product. */
    CHECK(math_rational_mul(rat(INT64_MAX, 2), rat(2, 1), &r) ==
                  MATH_BEDROCK_OK &&
              r.num == INT64_MAX && r.den == 1,
          "cross-cancel avoids false overflow");

    int cmp = 99;
    CHECK(math_rational_cmp(rat(1, 3), rat(2, 7), &cmp) == MATH_BEDROCK_OK &&
              cmp == 1,
          "1/3 > 2/7");
    CHECK(math_rational_cmp(rat(-5, 2), rat(-2, 1), &cmp) ==
                  MATH_BEDROCK_OK &&
              cmp == -1,
          "-5/2 < -2");
    CHECK(math_rational_cmp(rat(4, 6), rat(2, 3), &cmp) == MATH_BEDROCK_OK &&
              cmp == 0,
          "equal after normalization");
    /* Near-equal large rationals where cross-products overflow int64:
     * (2^62)/ (2^62-1) vs (2^62+1)/2^62 -- first is larger. */
    int64_t big = (int64_t)1 << 62;
    CHECK(math_rational_cmp(rat(big, big - 1), rat(big + 1, big), &cmp) ==
                  MATH_BEDROCK_OK &&
              cmp == 1,
          "large-magnitude cmp exact");
    CHECK(math_rational_cmp(rat(big + 1, big), rat(big, big - 1), &cmp) ==
                  MATH_BEDROCK_OK &&
              cmp == -1,
          "large-magnitude cmp exact, reversed");
    cmp = 99;
    CHECK(math_rational_cmp(bad, rat(1, 2), &cmp) ==
                  MATH_BEDROCK_ERR_INVALID &&
              cmp == 99,
          "cmp invalid, out untouched");

    bool holds = false;
    CHECK(math_rational_verify_identity(rat(1, 3), '+', rat(1, 6),
                                        rat(1, 2), &holds) ==
                  MATH_BEDROCK_OK &&
              holds,
          "identity 1/3+1/6=1/2 holds");
    holds = true;
    CHECK(math_rational_verify_identity(rat(1, 3), '+', rat(1, 6),
                                        rat(1, 3), &holds) ==
                  MATH_BEDROCK_OK &&
              !holds,
          "false identity is checked-and-false, not an error");
    holds = true;
    CHECK(math_rational_verify_identity(rat(INT64_MAX, 1), '*', rat(2, 1),
                                        rat(0, 1), &holds) ==
                  MATH_BEDROCK_ERR_OVERFLOW &&
              holds,
          "overflow identity is an error, out untouched");
    CHECK(math_rational_verify_identity(rat(1, 2), '^', rat(1, 2),
                                        rat(1, 4), &holds) ==
              MATH_BEDROCK_ERR_INVALID,
          "unknown op rejected");
}

static void test_formula(void) {
    bool v = false;
    /* A -> B under A=1,B=0 is false; A=0 is true. */
    CHECK(math_formula_eval("A B >", 1u << 0, &v) == MATH_BEDROCK_OK && !v,
          "implication false case");
    CHECK(math_formula_eval("A B >", 0, &v) == MATH_BEDROCK_OK && v,
          "implication vacuous case");
    CHECK(math_formula_eval("AB&", (1u << 0) | (1u << 1), &v) ==
                  MATH_BEDROCK_OK &&
              v,
          "whitespace optional");
    CHECK(math_formula_eval("1 0 |", 0, &v) == MATH_BEDROCK_OK && v,
          "constants");
    CHECK(math_formula_eval("A A ! &", 1u << 0, &v) == MATH_BEDROCK_OK && !v,
          "contradiction evaluates false");

    v = true;
    CHECK(math_formula_eval("A B", 0, &v) == MATH_BEDROCK_ERR_INVALID && v,
          "leftover operand rejected, out untouched");
    CHECK(math_formula_eval("&", 0, &v) == MATH_BEDROCK_ERR_INVALID,
          "stack underflow rejected");
    CHECK(math_formula_eval("", 0, &v) == MATH_BEDROCK_ERR_INVALID,
          "empty rejected");
    CHECK(math_formula_eval("A b &", 0, &v) == MATH_BEDROCK_ERR_INVALID,
          "unknown token rejected");
    CHECK(math_formula_eval(NULL, 0, &v) == MATH_BEDROCK_ERR_INVALID,
          "NULL rejected");

    bool taut = false;
    uint32_t counter = 0xdeadbeefu;
    /* Excluded middle: A | !A. */
    CHECK(math_formula_is_tautology("A A ! |", &taut, &counter) ==
                  MATH_BEDROCK_OK &&
              taut,
          "excluded middle is a tautology");
    /* A -> B is not; counterexample must actually falsify it. */
    taut = true;
    CHECK(math_formula_is_tautology("A B >", &taut, &counter) ==
                  MATH_BEDROCK_OK &&
              !taut,
          "A->B not a tautology");
    CHECK(math_formula_eval("A B >", counter, &v) == MATH_BEDROCK_OK && !v,
          "counterexample really falsifies");
    /* Contrapositive equivalence is a tautology. */
    CHECK(math_formula_is_tautology("A B > B ! A ! > =", &taut, NULL) ==
                  MATH_BEDROCK_OK &&
              taut,
          "contrapositive equivalence");

    bool sat = true;
    uint32_t witness = 0;
    CHECK(math_formula_is_satisfiable("A A ! &", &sat, &witness) ==
                  MATH_BEDROCK_OK &&
              !sat,
          "contradiction unsatisfiable");
    CHECK(math_formula_is_satisfiable("A B &", &sat, &witness) ==
                  MATH_BEDROCK_OK &&
              sat,
          "A&B satisfiable");
    CHECK(math_formula_eval("A B &", witness, &v) == MATH_BEDROCK_OK && v,
          "witness really satisfies");

    /* 17 distinct variables exceeds the exhaustive cap: fail closed,
     * never sample. A B C ... Q joined by &. */
    char big_formula[128];
    size_t pos = 0;
    for (int i = 0; i < 17; i++) {
        big_formula[pos++] = (char)('A' + i);
        big_formula[pos++] = ' ';
    }
    for (int i = 0; i < 16; i++) {
        big_formula[pos++] = '&';
        big_formula[pos++] = ' ';
    }
    big_formula[pos] = '\0';
    taut = true;
    CHECK(math_formula_is_tautology(big_formula, &taut, NULL) ==
                  MATH_BEDROCK_ERR_TOO_BIG &&
              taut,
          "17 vars over cap, out untouched");
}

static void test_proof(void) {
    MathProofResult res;
    /* Classic Hilbert proof of A -> A:
     * 1. (A->((A->A)->A)) -> ((A->(A->A)) -> (A->A))   [schema 2]
     * 2. A -> ((A->A) -> A)                            [schema 1]
     * 3. (A->(A->A)) -> (A->A)                         [MP 1,2]
     * 4. A -> (A->A)                                   [schema 1]
     * 5. A -> A                                        [MP 3,4] */
    MathProofStep proof[] = {
        {"A A A > A > > A A A > > A A > > >", MATH_JUSTIFY_AXIOM, -1, -1},
        {"A A A > A > >", MATH_JUSTIFY_AXIOM, -1, -1},
        {"A A A > > A A > >", MATH_JUSTIFY_MODUS_PONENS, 0, 1},
        {"A A A > >", MATH_JUSTIFY_AXIOM, -1, -1},
        {"A A >", MATH_JUSTIFY_MODUS_PONENS, 2, 3},
    };
    CHECK(math_proof_verify(proof, 5, &res) == MATH_BEDROCK_OK &&
              res.steps_verified == 5 && res.failing_step == (size_t)-1,
          "Hilbert proof of A->A verifies");

    /* Schema instances with compound P/Q. */
    MathProofStep compound[] = {
        {"A B & C A B & > >", MATH_JUSTIFY_AXIOM, -1, -1}, /* P->(Q->P) */
    };
    CHECK(math_proof_verify(compound, 1, &res) == MATH_BEDROCK_OK,
          "axiom schema with compound formulas");

    /* A non-instance claimed as axiom fails at step 0. */
    MathProofStep fake_axiom[] = {
        {"A B >", MATH_JUSTIFY_AXIOM, -1, -1},
    };
    CHECK(math_proof_verify(fake_axiom, 1, &res) == MATH_BEDROCK_ERR_PROOF &&
              res.failing_step == 0 && res.steps_verified == 0,
          "fake axiom rejected");

    /* Inconsistent metavariable binding: P->(Q->B) is not schema 1. */
    MathProofStep bad_binding[] = {
        {"A C B > >", MATH_JUSTIFY_AXIOM, -1, -1},
    };
    CHECK(math_proof_verify(bad_binding, 1, &res) == MATH_BEDROCK_ERR_PROOF,
          "metavariable must bind consistently");

    /* Modus ponens with swapped/wrong references fails. */
    MathProofStep bad_mp[] = {
        {"A A >", MATH_JUSTIFY_TAUTOLOGY, -1, -1},
        {"A", MATH_JUSTIFY_TAUTOLOGY, -1, -1}, /* A is not a tautology */
        {"A", MATH_JUSTIFY_MODUS_PONENS, 0, 1},
    };
    CHECK(math_proof_verify(bad_mp, 3, &res) == MATH_BEDROCK_ERR_PROOF &&
              res.failing_step == 1 && res.steps_verified == 1,
          "non-tautology step fails proof at that step");

    /* Circular / forward reference is not a proof. */
    MathProofStep circular[] = {
        {"A A >", MATH_JUSTIFY_MODUS_PONENS, 0, 0},
    };
    CHECK(math_proof_verify(circular, 1, &res) == MATH_BEDROCK_ERR_PROOF,
          "self-reference rejected");
    MathProofStep forward[] = {
        {"A", MATH_JUSTIFY_MODUS_PONENS, 1, 1},
        {"A A >", MATH_JUSTIFY_TAUTOLOGY, -1, -1},
    };
    CHECK(math_proof_verify(forward, 2, &res) == MATH_BEDROCK_ERR_PROOF &&
              res.failing_step == 0,
          "forward reference rejected");

    /* MP conclusion must be the consequent exactly, not a lookalike. */
    MathProofStep wrong_conclusion[] = {
        {"A B > A A B > > >", MATH_JUSTIFY_AXIOM, -1, -1}, /* P->(Q->P) */
        {"A B >", MATH_JUSTIFY_TAUTOLOGY, -1, -1},          /* not taut. */
    };
    CHECK(math_proof_verify(wrong_conclusion, 2, &res) ==
                  MATH_BEDROCK_ERR_PROOF &&
              res.failing_step == 1,
          "second step checked on its own justification");

    /* Unknown justification and malformed formula fail the proof. */
    MathProofStep unknown_just[] = {
        {"A A >", 99, -1, -1},
    };
    CHECK(math_proof_verify(unknown_just, 1, &res) == MATH_BEDROCK_ERR_PROOF,
          "unknown justification rejected");
    MathProofStep malformed[] = {
        {"A >", MATH_JUSTIFY_TAUTOLOGY, -1, -1},
    };
    CHECK(math_proof_verify(malformed, 1, &res) == MATH_BEDROCK_ERR_PROOF,
          "malformed formula fails proof");

    CHECK(math_proof_verify(proof, 0, &res) == MATH_BEDROCK_ERR_INVALID,
          "empty proof proves nothing");
    CHECK(math_proof_verify(NULL, 1, &res) == MATH_BEDROCK_ERR_INVALID,
          "NULL proof rejected");
    CHECK(math_proof_verify(proof, MATH_BEDROCK_MAX_PROOF_STEPS + 1, &res) ==
              MATH_BEDROCK_ERR_TOO_BIG,
          "over-cap proof rejected");
}

int main(void) {
    test_rational();
    test_formula();
    test_proof();
    if (failures) {
        printf("test_math_bedrock: %d failure(s)\n", failures);
        return 1;
    }
    printf("test_math_bedrock: OK\n");
    return 0;
}
