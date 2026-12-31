#ifndef EVAL_ANSWER_H
#define EVAL_ANSWER_H

#include "reasoning.h"

/* Reasoning-backed answer provider for the eval runner callback.
 *
 * This is the shipped binary's answering path behind
 * `agi eval run` (no --answers): a prompt is answered only when
 * it parses as a structured yes/no claim AND the reasoning
 * consult verifies that claim (or its explicit negation) from
 * ACCEPTED assertions in the canonical store:
 *
 *  - "yes" only when reasoning_consult_query verifies the claim
 *    (ACCEPTED support only; PROPOSED/DISPUTED/RETRACTED records
 *    are never positive evidence), or, for the transitive
 *    predicates is_a/causes, reasoning_consult_chain verifies a
 *    complete ACCEPTED-only chain;
 *  - "no" only when the explicit negated claim ("NOT <pred>")
 *    verifies the same way. Absence of evidence is never a "no";
 *  - everything else abstains (NULL): unparseable prompts, open
 *    questions without a yes/no marker, claims with only
 *    PROPOSED support, disputed twins, weak support below the
 *    deduction threshold. Abstention is counted by the runner
 *    in the denominator, never dropped or fabricated.
 *
 * The provider reads the assertion store and writes only
 * reasoning working state (hypotheses/evidence/conclusions, as
 * every consult does). It never adds, promotes, or retracts an
 * assertion; knowledge promotion stays gated on the free-being
 * ruling. It does not learn from the prompt: premises stated in
 * a prompt are not entered into the store, so a corpus case
 * whose premises exist only in its own prompt abstains unless
 * the store already holds ACCEPTED assertions for the claim.
 *
 * Honest limits: the parser covers a narrow set of structured
 * claim forms (below), not general language; exact-match
 * scoring and the corpus limits in eval_runner.h apply
 * unchanged -- a score here establishes no generalization and
 * is not capability evidence.
 *
 * Parsed forms (single-token subject/object, yes/no marker
 * required):
 *   Is <s> a|an <o>? yes/no        -> <s> is_a <o>
 *   Is <s> <pred> <o>? yes/no      -> <s> <pred> <o>
 *   Are all <s> <o>? yes/no        -> <s> is_a <o>
 *   Can a <s> be a|an <o>? yes/no  -> <s> is_a <o>
 *   Does <s> <pred> <o>? yes/no    -> <s> <pred> <o>
 *   <s> <pred> <o>? yes/no         -> <s> <pred> <o>
 */

typedef struct {
    ReasoningState* reasoning; /* borrowed; NULL abstains always */
    int prompts;      /* callbacks received */
    int parsed;       /* prompts parsed as a structured claim */
    int consulted;    /* reasoning consults performed */
    int answered_yes; /* verified claim */
    int answered_no;  /* verified explicit negation */
    int abstained;    /* NULL returned, counted by the runner */
} EvalAnswerContext;

/* Bind a context to a reasoning state. A never-initialized
 * state (zeroed, threshold unset) is reasoning_init'ed; a live
 * state is left untouched. Returns 0, or -1 on NULL context
 * (reasoning may be NULL: every prompt then abstains). */
int eval_answer_init(EvalAnswerContext* ctx, ReasoningState* reasoning);

/* EvalRunnerAnswerFn-compatible provider. ctx must be an
 * EvalAnswerContext from eval_answer_init (NULL abstains).
 * Returns "yes"/"no" only on a verified consult, else NULL. */
const char* eval_answer_reasoning(void* ctx, const char* family,
                                  const char* prompt);

#endif
