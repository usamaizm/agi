#include "spec_check.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>

static int id_well_formed(const char* id, size_t cap)
{
    size_t len;
    if (!id || !memchr(id, '\0', cap)) return 0;
    len = strlen(id);
    return len > 0 && len < cap;
}

static int clause_well_formed(const SpecRecord* spec,
                              const SpecClause* c)
{
    if (c->kind != SPEC_CLAUSE_PRE && c->kind != SPEC_CLAUSE_POST &&
        c->kind != SPEC_CLAUSE_INVARIANT) {
        return 0;
    }
    if (c->op < SPEC_OP_LT || c->op > SPEC_OP_GT) return 0;

    /* LHS: preconditions speak about inputs; postconditions and
     * invariants must constrain an output, or they constrain
     * nothing the program does. */
    if (c->kind == SPEC_CLAUSE_PRE) {
        if (c->lhs_kind != SPEC_VAR_INPUT) return 0;
        if (c->lhs_index < 0 || c->lhs_index >= spec->input_count) {
            return 0;
        }
    } else {
        if (c->lhs_kind != SPEC_VAR_OUTPUT) return 0;
        if (c->lhs_index < 0 || c->lhs_index >= spec->output_count) {
            return 0;
        }
    }

    switch (c->rhs_kind) {
        case SPEC_VAR_INPUT:
            return c->rhs_index >= 0 &&
                   c->rhs_index < spec->input_count;
        case SPEC_VAR_OUTPUT:
            if (c->kind == SPEC_CLAUSE_PRE) return 0;
            return c->rhs_index >= 0 &&
                   c->rhs_index < spec->output_count;
        case SPEC_VAR_CONST:
            return isfinite(c->rhs_const);
        default:
            return 0;
    }
}

int spec_record_validate(const SpecRecord* spec)
{
    long cases = 1;
    int post_count = 0;
    int i;

    if (!spec) return -1;
    if (!id_well_formed(spec->id, sizeof(spec->id))) return -1;
    if (spec->input_count < 1 ||
        spec->input_count > SPEC_CHECK_MAX_INPUTS) {
        return -1;
    }
    if (spec->output_count < 1 ||
        spec->output_count > SPEC_CHECK_MAX_OUTPUTS) {
        return -1;
    }
    if (spec->clause_count < 1 ||
        spec->clause_count > SPEC_CHECK_MAX_CLAUSES) {
        return -1;
    }
    if (spec->step_budget <= 0) return -1;

    for (i = 0; i < spec->input_count; i++) {
        long span;
        if (spec->input_lo[i] > spec->input_hi[i]) return -1;
        span = (long)spec->input_hi[i] - (long)spec->input_lo[i] + 1;
        if (span <= 0 || cases > SPEC_CHECK_MAX_CASES / span) {
            return -1; /* domain beyond the bounded checker */
        }
        cases *= span;
    }

    for (i = 0; i < spec->clause_count; i++) {
        if (!clause_well_formed(spec, &spec->clauses[i])) return -1;
        if (spec->clauses[i].kind == SPEC_CLAUSE_POST) post_count++;
    }
    /* No postcondition: nothing is claimed about the program's
     * behaviour, so nothing can be checked. Vacuous by shape. */
    if (post_count == 0) return -1;
    return 0;
}

static double var_value(SpecVarKind kind, int index, double constant,
                        const float* inputs, const float* outputs)
{
    if (kind == SPEC_VAR_INPUT) return (double)inputs[index];
    if (kind == SPEC_VAR_OUTPUT) return (double)outputs[index];
    return constant;
}

static int relation_holds(SpecRelOp op, double lhs, double rhs)
{
    switch (op) {
        case SPEC_OP_LT: return lhs < rhs;
        case SPEC_OP_LE: return lhs <= rhs;
        case SPEC_OP_EQ: return lhs == rhs;
        case SPEC_OP_NE: return lhs != rhs;
        case SPEC_OP_GE: return lhs >= rhs;
        case SPEC_OP_GT: return lhs > rhs;
        default: return 0;
    }
}

static int clauses_hold(const SpecRecord* spec, SpecClauseKind kind,
                        const float* inputs, const float* outputs)
{
    int i;
    for (i = 0; i < spec->clause_count; i++) {
        const SpecClause* c = &spec->clauses[i];
        double lhs, rhs;
        if (c->kind != kind) continue;
        lhs = var_value(c->lhs_kind, c->lhs_index, 0.0,
                        inputs, outputs);
        rhs = var_value(c->rhs_kind, c->rhs_index, c->rhs_const,
                        inputs, outputs);
        if (!relation_holds(c->op, lhs, rhs)) return 0;
    }
    return 1;
}

static int program_is_pure(const CodegenProgram* program)
{
    int i;
    for (i = 0; i < program->code_len; i++) {
        CodegenOp op = program->code[i].op;
        if (op == CG_OP_ACC_READ || op == CG_OP_KG_QUERY ||
            op == CG_OP_KG_ASSERT) {
            return 0;
        }
    }
    return 1;
}

static void record_counterexample(SpecReport* report,
                                  const SpecRecord* spec,
                                  const float* inputs,
                                  const CodegenOutputs* outputs)
{
    int i;
    if (report->has_counterexample) return;
    report->has_counterexample = 1;
    for (i = 0; i < spec->input_count; i++) {
        report->counterexample_inputs[i] = inputs[i];
    }
    report->counterexample_output_count =
        outputs ? outputs->count : 0;
    if (outputs) {
        int n = outputs->count;
        if (n > SPEC_CHECK_MAX_OUTPUTS) n = SPEC_CHECK_MAX_OUTPUTS;
        for (i = 0; i < n; i++) {
            report->counterexample_outputs[i] = outputs->values[i];
        }
    }
}

int spec_check_program(const SpecRecord* spec,
                       const CodegenProgram* program,
                       SpecReport* report)
{
    float inputs[SPEC_CHECK_MAX_INPUTS] = {0.0f, 0.0f, 0.0f, 0.0f};
    float trivial[SPEC_CHECK_MAX_OUTPUTS] = {0.0f, 0.0f, 0.0f, 0.0f};
    int coords[SPEC_CHECK_MAX_INPUTS];
    int i;
    int trivial_ok = 1;

    if (!spec || !program || !report) return -1;
    memset(report, 0, sizeof(*report));

    if (spec_record_validate(spec) != 0 ||
        codegen_validate(program) != AGI_OK ||
        !program_is_pure(program)) {
        report->verdict = SPEC_VERDICT_INVALID;
        return 0;
    }

    for (i = 0; i < spec->input_count; i++) {
        coords[i] = spec->input_lo[i];
    }

    for (;;) {
        CodegenInputs in;
        CodegenOutputs out;
        agi_status st;

        for (i = 0; i < spec->input_count; i++) {
            inputs[i] = (float)coords[i];
        }
        report->cases_total++;

        if (clauses_hold(spec, SPEC_CLAUSE_PRE, inputs, trivial)) {
            report->cases_checked++;

            /* Vacuity probe: would emitting zeros pass? */
            if (trivial_ok &&
                !(clauses_hold(spec, SPEC_CLAUSE_POST,
                               inputs, trivial) &&
                  clauses_hold(spec, SPEC_CLAUSE_INVARIANT,
                               inputs, trivial))) {
                trivial_ok = 0;
            }

            memset(&in, 0, sizeof(in));
            in.count = spec->input_count;
            for (i = 0; i < spec->input_count; i++) {
                in.values[i] = inputs[i];
            }
            memset(&out, 0, sizeof(out));
            st = codegen_interpret(program, &in, &out,
                                   spec->step_budget);
            if (st != AGI_OK || out.count != spec->output_count) {
                if (report->verdict == SPEC_VERDICT_PASS) {
                    report->verdict = SPEC_VERDICT_PROGRAM_ERROR;
                }
                record_counterexample(report, spec, inputs, &out);
            } else if (!clauses_hold(spec, SPEC_CLAUSE_POST,
                                     inputs, out.values) ||
                       !clauses_hold(spec, SPEC_CLAUSE_INVARIANT,
                                     inputs, out.values)) {
                report->violations++;
                if (report->verdict == SPEC_VERDICT_PASS) {
                    report->verdict = SPEC_VERDICT_VIOLATION;
                }
                record_counterexample(report, spec, inputs, &out);
            }
        }

        /* Advance the odometer over the bounded domain. */
        i = spec->input_count - 1;
        while (i >= 0 && coords[i] == spec->input_hi[i]) {
            coords[i] = spec->input_lo[i];
            i--;
        }
        if (i < 0) break;
        coords[i]++;
    }

    report->trivial_satisfies = trivial_ok;

    /* Vacuity outranks the candidate's own result: a spec the
     * trivial program satisfies certifies nothing, even when the
     * candidate also satisfies it -- and an unsatisfiable
     * precondition certifies nothing either. */
    if (report->cases_checked == 0) {
        report->verdict = SPEC_VERDICT_UNSAT_PRE;
    } else if (trivial_ok) {
        report->verdict = SPEC_VERDICT_VACUOUS;
    }
    return 0;
}

int spec_obligation_from_report(const SpecRecord* spec,
                                const SpecReport* report,
                                const char* candidate_digest,
                                SpecObligation* out)
{
    SpecObligation obligation;

    if (!spec || !report || !out) return -1;
    if (spec_record_validate(spec) != 0) return -1;
    if (report->verdict != SPEC_VERDICT_PASS) return -1;
    if (report->cases_checked <= 0 || report->violations != 0) {
        return -1;
    }
    if (report->trivial_satisfies) return -1;
    if (!candidate_digest || candidate_digest[0] == '\0' ||
        strlen(candidate_digest) >= sizeof(obligation.candidate_digest)) {
        return -1;
    }

    memset(&obligation, 0, sizeof(obligation));
    safe_strcpy(obligation.spec_id, spec->id, sizeof(obligation.spec_id));
    safe_strcpy(obligation.candidate_digest, candidate_digest, sizeof(obligation.candidate_digest));
    obligation.verdict = SPEC_VERDICT_PASS;
    obligation.cases_checked = report->cases_checked;
    obligation.violations = 0;
    *out = obligation;
    return 0;
}

int spec_check_rsi_citation(const RsiLoop* loop, int proposal_id,
                            const SpecObligation* obligation)
{
    const RsiProposal* proposal;

    if (!loop || !obligation) return -1;
    if (obligation->verdict != SPEC_VERDICT_PASS) return -1;
    if (obligation->cases_checked <= 0 ||
        obligation->violations != 0) {
        return -1;
    }
    if (!id_well_formed(obligation->spec_id,
                        sizeof(obligation->spec_id)) ||
        !id_well_formed(obligation->candidate_digest,
                        sizeof(obligation->candidate_digest))) {
        return -1;
    }
    proposal = rsi_loop_get(loop, proposal_id);
    if (!proposal) return -1;
    if (proposal->stage != RSI_STAGE_EVALUATED_PASS) return -1;
    if (strcmp(proposal->candidate_digest,
               obligation->candidate_digest) != 0) {
        return -1;
    }
    return 0;
}

const char* spec_verdict_name(SpecVerdict verdict)
{
    switch (verdict) {
        case SPEC_VERDICT_PASS: return "pass";
        case SPEC_VERDICT_VIOLATION: return "violation";
        case SPEC_VERDICT_VACUOUS: return "vacuous";
        case SPEC_VERDICT_UNSAT_PRE: return "unsat-precondition";
        case SPEC_VERDICT_PROGRAM_ERROR: return "program-error";
        case SPEC_VERDICT_INVALID: return "invalid";
        default: return "unknown";
    }
}
