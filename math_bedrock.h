#ifndef MATH_BEDROCK_H
#define MATH_BEDROCK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Mathematical bedrock: exact verification, nothing else.
 *
 * Mathematics is the foundation layer: binary 0/1, true/false, and
 * exact arithmetic do not depend on testimony, confidence, or who
 * asserted a claim. This infrastructure provides two verifiers:
 *
 *   1. Exact rational arithmetic. No floating point anywhere: a
 *      rational is a normalized int64 numerator/denominator pair,
 *      every operation is overflow-checked, and an operation that
 *      cannot be represented exactly fails closed with its output
 *      untouched instead of rounding into a plausible wrong answer.
 *
 *   2. A propositional proof checker. Formulas are written in
 *      reverse Polish notation over variables A-Z, constants 0/1,
 *      and operators ! (not), & (and), | (or), > (implies),
 *      = (if and only if); whitespace is ignored. A proof is a
 *      sequence of steps, each justified as an instance of a fixed
 *      Hilbert axiom schema, by modus ponens over two earlier steps,
 *      or as an exhaustively verified tautology. The checker verifies
 *      a presented proof; it searches for nothing, invents nothing,
 *      and a step that does not check fails the whole proof at that
 *      step. Tautology/satisfiability checks are exhaustive over the
 *      variables present (at most MATH_BEDROCK_MAX_TAUTOLOGY_VARS)
 *      and return a concrete counterexample/witness assignment.
 *
 * This is infrastructure beside node_bus/platonic/knowledge_base, not
 * a registered module, and has no production caller yet. Verifying a
 * proof or an identity here promotes no knowledge: whether a verified
 * formal claim enters the knowledge graph, and with what status, is a
 * separate decision governed by the promotion contract, not by this
 * file. All functions are pure and deterministic.
 */

#define MATH_BEDROCK_MAX_NODES 127
#define MATH_BEDROCK_MAX_TAUTOLOGY_VARS 16
#define MATH_BEDROCK_MAX_PROOF_STEPS 256

typedef enum {
    MATH_BEDROCK_OK = 0,
    MATH_BEDROCK_ERR_INVALID = -1,  /* NULL, malformed formula, bad op */
    MATH_BEDROCK_ERR_OVERFLOW = -2, /* exact result not representable */
    MATH_BEDROCK_ERR_TOO_BIG = -3,  /* nodes/vars/steps over the cap */
    MATH_BEDROCK_ERR_PROOF = -4     /* a proof step does not check */
} MathBedrockStatus;

/* Normalized: den > 0, gcd(|num|, den) == 1, zero is 0/1. */
typedef struct {
    int64_t num;
    int64_t den;
} MathRational;

/* Build a normalized rational. den == 0, or INT64_MIN on either side
 * (whose magnitude is not representable), is rejected. */
int math_rational_make(int64_t num, int64_t den, MathRational* out);

/* Exact arithmetic. Inputs must already be normalized (as produced by
 * math_rational_make or these operations); unnormalized inputs are
 * rejected rather than silently trusted. On overflow *out is
 * untouched. Division by a zero rational is MATH_BEDROCK_ERR_INVALID. */
int math_rational_add(MathRational a, MathRational b, MathRational* out);
int math_rational_sub(MathRational a, MathRational b, MathRational* out);
int math_rational_mul(MathRational a, MathRational b, MathRational* out);
int math_rational_div(MathRational a, MathRational b, MathRational* out);
int math_rational_neg(MathRational a, MathRational* out);

/* -1, 0, or 1 as a < b, a == b, a > b. Exact; inputs must be
 * normalized. On invalid input returns MATH_BEDROCK_ERR_INVALID and
 * *out_cmp is untouched. */
int math_rational_cmp(MathRational a, MathRational b, int* out_cmp);

/*
 * Verify a rational identity a <op> b == expected exactly, op one of
 * '+', '-', '*', '/'. A false identity is a successful verification
 * with *out_holds == false; overflow or an invalid input is an error
 * with *out_holds untouched. "Checked and false" and "could not
 * check" are never conflated.
 */
int math_rational_verify_identity(MathRational a, char op, MathRational b,
                                  MathRational expected, bool* out_holds);

/*
 * Evaluate one RPN formula under an assignment: bit (v - 'A') of
 * assignment_mask is the truth value of variable v. Malformed
 * formulas (unknown token, stack underflow, leftover operands, empty)
 * are rejected with *out untouched.
 */
int math_formula_eval(const char* formula, uint32_t assignment_mask,
                      bool* out);

/*
 * Exhaustive tautology check over the distinct variables present.
 * On success *out_is_tautology says whether every assignment makes
 * the formula true; when false and counterexample_mask is non-NULL,
 * it receives a concrete falsifying assignment (bits for variables
 * not present are 0). More than MATH_BEDROCK_MAX_TAUTOLOGY_VARS
 * distinct variables is MATH_BEDROCK_ERR_TOO_BIG, never a sampled
 * guess. Outputs are untouched on error.
 */
int math_formula_is_tautology(const char* formula, bool* out_is_tautology,
                              uint32_t* counterexample_mask);

/* Dual of the above: satisfiable, with a concrete witness assignment
 * when one exists. Same caps and fail-closed rules. */
int math_formula_is_satisfiable(const char* formula, bool* out_satisfiable,
                                uint32_t* witness_mask);

typedef enum {
    /* Instance of a fixed Hilbert axiom schema:
     *   P -> (Q -> P)
     *   (P -> (Q -> R)) -> ((P -> Q) -> (P -> R))
     *   (!Q -> !P) -> (P -> Q)
     * where P/Q/R are arbitrary formulas, matched structurally. */
    MATH_JUSTIFY_AXIOM = 0,
    /* ref_a is an earlier step X -> Y, ref_b is an earlier step X,
     * and this step is Y (structural equality throughout). */
    MATH_JUSTIFY_MODUS_PONENS = 1,
    /* Exhaustively verified tautology (same cap as above). */
    MATH_JUSTIFY_TAUTOLOGY = 2
} MathJustification;

typedef struct {
    const char* formula; /* RPN, as above */
    int justification;   /* MathJustification */
    int ref_a;           /* modus ponens only; -1 otherwise */
    int ref_b;           /* modus ponens only; -1 otherwise */
} MathProofStep;

typedef struct {
    size_t steps_verified; /* steps that checked, in order */
    size_t failing_step;   /* index of first bad step, or (size_t)-1 */
} MathProofResult;

/*
 * Verify a whole proof in order. Every step must check under its
 * stated justification; references must point to strictly earlier
 * steps (no forward or self reference, so no circular proof). On
 * MATH_BEDROCK_ERR_PROOF, result (when non-NULL) names the first
 * failing step and how many steps verified before it. On success
 * steps_verified == count and failing_step == (size_t)-1. An empty
 * proof proves nothing and is MATH_BEDROCK_ERR_INVALID.
 */
int math_proof_verify(const MathProofStep* steps, size_t count,
                      MathProofResult* result);

#endif
