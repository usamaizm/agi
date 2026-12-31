#ifndef SPEC_CHECK_H
#define SPEC_CHECK_H

/* Spec records + bounded checker for codegen/RSI (frontier slice 4).
 *
 * Infrastructure beside rsi_loop, not a registered stock module.
 * A spec states preconditions, postconditions, and invariants as
 * relation clauses over a bounded integer input domain and the
 * program's emitted outputs. The checker exhaustively enumerates
 * every input vector in the domain, runs the candidate codegen
 * program through codegen_interpret() under a step budget, and
 * judges every precondition-satisfying case against the
 * postconditions and invariants.
 *
 * Vacuous-spec rejection (the vericoding failure mode: a spec so
 * weak the trivial program passes) is part of the checker, not an
 * afterthought. A spec is rejected as vacuous when:
 *   - it states no postcondition at all, or
 *   - its preconditions admit no input in the domain (the
 *     implication holds vacuously), or
 *   - the trivial program -- emit 0 for every declared output --
 *     satisfies every postcondition and invariant on every
 *     precondition-satisfying case.
 * A vacuous spec can never produce a passing verdict or an
 * obligation record, however good the candidate is.
 *
 * Pure-program discipline: candidates using state-dependent or
 * side-effecting ops (ACC_READ, KG_QUERY, KG_ASSERT) are rejected
 * before any case runs. Bounded checking is only meaningful for a
 * pure function of its inputs; a program that reads accumulators
 * or writes the knowledge graph is not one. This also means the
 * checker itself has no side effects on system state.
 *
 * Obligation records: a passing check can be frozen into a
 * SpecObligation bound to the candidate digest and the spec id.
 * spec_check_rsi_citation() is the gate a promote path must pass
 * to cite spec evidence: the obligation must exist, be a pass,
 * match the proposal's exact candidate digest, and the proposal
 * must be at EVALUATED_PASS. It records nothing and promotes
 * nothing; rsi_loop_promote() does not consult it yet, so citing
 * is opt-in evidence, not yet an enforced promotion requirement.
 *
 * Honest limits: bounded checking over a bounded domain. It proves
 * the spec on the enumerated inputs only -- not general
 * correctness, not behaviour outside the domain, not termination
 * beyond the step budget. Clauses are single relations (no
 * disjunction, no quantification); richer specs need richer
 * records, not looser checking.
 */

#include "code_generation.h"
#include "rsi_loop.h"

#define SPEC_CHECK_MAX_INPUTS 4
#define SPEC_CHECK_MAX_OUTPUTS 4
#define SPEC_CHECK_MAX_CLAUSES 32
#define SPEC_CHECK_MAX_CASES 4096
#define SPEC_CHECK_ID_MAX 48
#define SPEC_CHECK_DIGEST_MAX 80

typedef enum {
    SPEC_CLAUSE_PRE = 0,   /* over inputs/constants only */
    SPEC_CLAUSE_POST,      /* over outputs vs inputs/constants/outputs */
    SPEC_CLAUSE_INVARIANT  /* over outputs; must hold on every case */
} SpecClauseKind;

typedef enum {
    SPEC_OP_LT = 0,
    SPEC_OP_LE,
    SPEC_OP_EQ,
    SPEC_OP_NE,
    SPEC_OP_GE,
    SPEC_OP_GT
} SpecRelOp;

typedef enum {
    SPEC_VAR_INPUT = 0,
    SPEC_VAR_OUTPUT,
    SPEC_VAR_CONST
} SpecVarKind;

/* One relation: lhs <op> rhs. lhs is an input (PRE) or an output
 * (POST/INVARIANT); rhs is an input, an output, or a constant. */
typedef struct {
    SpecClauseKind kind;
    SpecVarKind lhs_kind;
    int lhs_index;
    SpecRelOp op;
    SpecVarKind rhs_kind;
    int rhs_index;    /* unused for SPEC_VAR_CONST */
    double rhs_const; /* unused unless SPEC_VAR_CONST */
} SpecClause;

typedef struct {
    char id[SPEC_CHECK_ID_MAX];
    int input_count;                       /* 1..SPEC_CHECK_MAX_INPUTS */
    int input_lo[SPEC_CHECK_MAX_INPUTS];   /* inclusive integer domain */
    int input_hi[SPEC_CHECK_MAX_INPUTS];
    int output_count;                      /* exact emit count required */
    SpecClause clauses[SPEC_CHECK_MAX_CLAUSES];
    int clause_count;
    long step_budget;                      /* per-case interpreter budget */
} SpecRecord;

typedef enum {
    SPEC_VERDICT_PASS = 0,
    SPEC_VERDICT_VIOLATION,      /* a case broke post/invariant */
    SPEC_VERDICT_VACUOUS,        /* trivial program satisfies spec */
    SPEC_VERDICT_UNSAT_PRE,      /* no input satisfies preconditions */
    SPEC_VERDICT_PROGRAM_ERROR,  /* interpret error / wrong emit count */
    SPEC_VERDICT_INVALID         /* malformed spec or program */
} SpecVerdict;

typedef struct {
    SpecVerdict verdict;
    long cases_total;      /* domain size enumerated */
    long cases_checked;    /* precondition-satisfying cases judged */
    long violations;       /* judged cases breaking post/invariant */
    int trivial_satisfies; /* 1 when the zero-emit program passes */
    /* First counterexample (violation or program error), if any. */
    int has_counterexample;
    float counterexample_inputs[SPEC_CHECK_MAX_INPUTS];
    float counterexample_outputs[SPEC_CHECK_MAX_OUTPUTS];
    int counterexample_output_count;
} SpecReport;

/* Frozen evidence from a passing check. Only a PASS report can
 * become an obligation; every other verdict rejects untouched. */
typedef struct {
    char spec_id[SPEC_CHECK_ID_MAX];
    char candidate_digest[SPEC_CHECK_DIGEST_MAX];
    SpecVerdict verdict;   /* always SPEC_VERDICT_PASS when valid */
    long cases_checked;
    long violations;       /* always 0 when valid */
} SpecObligation;

/* Validate a spec record's shape. 0 well-formed, -1 malformed.
 * Well-formed is not the same as non-vacuous; vacuity is decided
 * by spec_check_program() against the enumerated domain. */
int spec_record_validate(const SpecRecord* spec);

/* Exhaustively check a pure codegen program against a spec.
 * Returns 0 and fills *report for every decidable outcome
 * (including violation/vacuous/unsat verdicts); -1 with report
 * untouched only for NULL arguments. */
int spec_check_program(const SpecRecord* spec,
                       const CodegenProgram* program,
                       SpecReport* report);

/* Freeze a passing report into an obligation bound to a candidate
 * digest. -1 (out untouched) unless the report is a pass with at
 * least one judged case and the digest is a non-empty string that
 * fits. */
int spec_obligation_from_report(const SpecRecord* spec,
                                const SpecReport* report,
                                const char* candidate_digest,
                                SpecObligation* out);

/* Gate for citing spec evidence on an RSI promote path: 0 only
 * when the obligation is a valid pass, its digest matches the
 * proposal's exact candidate digest, and the proposal is at
 * EVALUATED_PASS. Records and promotes nothing. */
int spec_check_rsi_citation(const RsiLoop* loop, int proposal_id,
                            const SpecObligation* obligation);

const char* spec_verdict_name(SpecVerdict verdict);

#endif
