#include "spec_check.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* out = in + in */
static void program_double(CodegenProgram* p)
{
    codegen_program_init(p, "test-spec-check");
    p->code[0] = (CodegenInstr){CG_OP_LOAD_INPUT, 0};
    p->code[1] = (CodegenInstr){CG_OP_LOAD_INPUT, 0};
    p->code[2] = (CodegenInstr){CG_OP_ADD, 0};
    p->code[3] = (CodegenInstr){CG_OP_EMIT, 0};
    p->code[4] = (CodegenInstr){CG_OP_HALT, 0};
    p->code_len = 5;
}

/* out = in */
static void program_identity(CodegenProgram* p)
{
    codegen_program_init(p, "test-spec-check");
    p->code[0] = (CodegenInstr){CG_OP_LOAD_INPUT, 0};
    p->code[1] = (CodegenInstr){CG_OP_EMIT, 0};
    p->code[2] = (CodegenInstr){CG_OP_HALT, 0};
    p->code_len = 3;
}

/* Spec: domain [-2,3], pre in >= 1, post out > in, invariant
 * out >= 0. The trivial zero-emit program fails post on every
 * admitted case, so the spec is not vacuous. */
static void spec_growth(SpecRecord* spec)
{
    memset(spec, 0, sizeof(*spec));
    strcpy(spec->id, "growth-v1");
    spec->input_count = 1;
    spec->input_lo[0] = -2;
    spec->input_hi[0] = 3;
    spec->output_count = 1;
    spec->step_budget = 100;
    spec->clauses[0] = (SpecClause){SPEC_CLAUSE_PRE, SPEC_VAR_INPUT, 0,
                                    SPEC_OP_GE, SPEC_VAR_CONST, 0, 1.0};
    spec->clauses[1] = (SpecClause){SPEC_CLAUSE_POST, SPEC_VAR_OUTPUT, 0,
                                    SPEC_OP_GT, SPEC_VAR_INPUT, 0, 0.0};
    spec->clauses[2] = (SpecClause){SPEC_CLAUSE_INVARIANT,
                                    SPEC_VAR_OUTPUT, 0, SPEC_OP_GE,
                                    SPEC_VAR_CONST, 0, 0.0};
    spec->clause_count = 3;
}

int main(void)
{
    SpecRecord spec;
    SpecReport report;
    CodegenProgram program;

    spec_growth(&spec);
    assert(spec_record_validate(&spec) == 0);

    /* Passing candidate: exhaustive over the domain, only the
     * precondition-satisfying cases judged. */
    program_double(&program);
    assert(spec_check_program(&spec, &program, &report) == 0);
    assert(report.verdict == SPEC_VERDICT_PASS);
    assert(report.cases_total == 6);
    assert(report.cases_checked == 3);
    assert(report.violations == 0);
    assert(report.trivial_satisfies == 0);
    assert(report.has_counterexample == 0);
    assert(strcmp(spec_verdict_name(report.verdict), "pass") == 0);

    /* Spec-violating candidate rejected with a counterexample. */
    program_identity(&program);
    assert(spec_check_program(&spec, &program, &report) == 0);
    assert(report.verdict == SPEC_VERDICT_VIOLATION);
    assert(report.violations == 3);
    assert(report.has_counterexample == 1);
    assert(report.counterexample_inputs[0] == 1.0f);
    assert(report.counterexample_outputs[0] == 1.0f);
    assert(report.counterexample_output_count == 1);

    /* Vacuous spec: post out >= 0 is satisfied by emitting zero,
     * so even the good candidate cannot pass under it. */
    {
        SpecRecord weak = spec;
        strcpy(weak.id, "weak-v1");
        weak.clauses[1] = (SpecClause){SPEC_CLAUSE_POST,
                                       SPEC_VAR_OUTPUT, 0, SPEC_OP_GE,
                                       SPEC_VAR_CONST, 0, 0.0};
        program_double(&program);
        assert(spec_check_program(&weak, &program, &report) == 0);
        assert(report.verdict == SPEC_VERDICT_VACUOUS);
        assert(report.trivial_satisfies == 1);
        assert(report.cases_checked == 3);
    }

    /* Unsatisfiable precondition: implication holds vacuously. */
    {
        SpecRecord unsat = spec;
        strcpy(unsat.id, "unsat-v1");
        unsat.clauses[0].rhs_const = 100.0;
        program_double(&program);
        assert(spec_check_program(&unsat, &program, &report) == 0);
        assert(report.verdict == SPEC_VERDICT_UNSAT_PRE);
        assert(report.cases_checked == 0);
    }

    /* No postcondition: malformed, never checked. */
    {
        SpecRecord empty = spec;
        empty.clause_count = 1; /* precondition only */
        assert(spec_record_validate(&empty) == -1);
        program_double(&program);
        assert(spec_check_program(&empty, &program, &report) == 0);
        assert(report.verdict == SPEC_VERDICT_INVALID);
    }

    /* Domain beyond the bound rejects fail-closed. */
    {
        SpecRecord huge = spec;
        huge.input_lo[0] = 0;
        huge.input_hi[0] = SPEC_CHECK_MAX_CASES; /* one too many */
        assert(spec_record_validate(&huge) == -1);
    }

    /* Side-effecting candidate rejected before any case runs. */
    {
        codegen_program_init(&program, "test-spec-check");
        strcpy(program.strings[0], "a|b|c");
        program.string_count = 1;
        program.code[0] = (CodegenInstr){CG_OP_KG_ASSERT, 0};
        program.code[1] = (CodegenInstr){CG_OP_EMIT, 0};
        program.code[2] = (CodegenInstr){CG_OP_HALT, 0};
        program.code_len = 3;
        assert(spec_check_program(&spec, &program, &report) == 0);
        assert(report.verdict == SPEC_VERDICT_INVALID);
        assert(report.cases_total == 0);
    }

    /* Program error (emits nothing) is its own verdict. */
    {
        codegen_program_init(&program, "test-spec-check");
        program.code[0] = (CodegenInstr){CG_OP_HALT, 0};
        program.code_len = 1;
        assert(spec_check_program(&spec, &program, &report) == 0);
        assert(report.verdict == SPEC_VERDICT_PROGRAM_ERROR);
        assert(report.has_counterexample == 1);
        assert(report.counterexample_output_count == 0);
    }

    /* NULL arguments reject with the report untouched. */
    report.verdict = SPEC_VERDICT_VIOLATION;
    assert(spec_check_program(NULL, &program, &report) == -1);
    assert(report.verdict == SPEC_VERDICT_VIOLATION);

    /* Obligation: only a pass freezes, bound to spec + digest. */
    {
        SpecObligation obligation;
        SpecReport pass_report;
        program_double(&program);
        assert(spec_check_program(&spec, &program, &pass_report) == 0);
        memset(&obligation, 0x5a, sizeof(obligation));
        assert(spec_obligation_from_report(&spec, &pass_report,
                                           "digest-abc",
                                           &obligation) == 0);
        assert(strcmp(obligation.spec_id, "growth-v1") == 0);
        assert(strcmp(obligation.candidate_digest, "digest-abc") == 0);
        assert(obligation.verdict == SPEC_VERDICT_PASS);
        assert(obligation.cases_checked == 3);
        assert(obligation.violations == 0);

        /* A vacuous report cannot become an obligation, and the
         * output stays untouched. */
        {
            SpecRecord weak = spec;
            SpecObligation sentinel;
            weak.clauses[1] = (SpecClause){SPEC_CLAUSE_POST,
                                           SPEC_VAR_OUTPUT, 0,
                                           SPEC_OP_GE, SPEC_VAR_CONST,
                                           0, 0.0};
            assert(spec_check_program(&weak, &program, &report) == 0);
            memset(&sentinel, 0x5a, sizeof(sentinel));
            obligation = sentinel;
            assert(spec_obligation_from_report(&weak, &report,
                                               "digest-abc",
                                               &obligation) == -1);
            assert(memcmp(&obligation, &sentinel,
                          sizeof(obligation)) == 0);
        }

        /* RSI citation gate: digest-bound, evaluated-pass only. */
        {
            RsiLoop loop;
            RsiBar bar = {0.05, 0, 100, 1};
            RsiSandboxRecord sandbox;
            RsiEvaluationRecord evaluation = {0.50, 0.60, 200, 0, 0};
            int id;
            SpecObligation good;

            assert(spec_obligation_from_report(&spec, &pass_report,
                                               "digest-abc",
                                               &good) == 0);
            rsi_loop_init(&loop);
            id = rsi_loop_propose(&loop, 0, "codegen", "digest-abc",
                                  &bar);
            assert(id > 0);
            /* Not yet evaluated: citation refused. */
            assert(spec_check_rsi_citation(&loop, id, &good) == -1);

            memset(&sandbox, 0, sizeof(sandbox));
            sandbox.build_pass = 1;
            sandbox.test_pass = 1;
            sandbox.sanitizer_pass = 1;
            strcpy(sandbox.candidate_digest, "digest-abc");
            assert(rsi_loop_record_sandbox(&loop, id, &sandbox) == 0);
            assert(rsi_loop_record_evaluation(&loop, id,
                                              &evaluation) == 1);
            assert(spec_check_rsi_citation(&loop, id, &good) == 0);

            /* Wrong digest, unknown proposal, NULL all refuse. */
            {
                SpecObligation wrong = good;
                strcpy(wrong.candidate_digest, "digest-xyz");
                assert(spec_check_rsi_citation(&loop, id,
                                               &wrong) == -1);
            }
            assert(spec_check_rsi_citation(&loop, 9999, &good) == -1);
            assert(spec_check_rsi_citation(&loop, id, NULL) == -1);

            /* Citation promoted nothing. */
            assert(rsi_loop_get(&loop, id)->stage ==
                   RSI_STAGE_EVALUATED_PASS);
        }
    }

    printf("test_spec_check: OK\n");
    return 0;
}
