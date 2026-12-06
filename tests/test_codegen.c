#include "code_generation.h"
#include "accumulators.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int feq(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    code_generation_init(code_generation_module_state());
    accumulators_init(accumulators_module_state());

    /* hand-written program: (a + b) * c with a=2, b=3, c=4 -> 20 */
    CodegenProgram p;
    codegen_program_init(&p, "test-codegen-1");
    p.constants[0] = 4.0f;
    p.const_count = 1;
    p.code[0] = (CodegenInstr){CG_OP_LOAD_INPUT, 0};
    p.code[1] = (CodegenInstr){CG_OP_LOAD_INPUT, 1};
    p.code[2] = (CodegenInstr){CG_OP_ADD, 0};
    p.code[3] = (CodegenInstr){CG_OP_PUSH_CONST, 0};
    p.code[4] = (CodegenInstr){CG_OP_MUL, 0};
    p.code[5] = (CodegenInstr){CG_OP_EMIT, 0};
    p.code[6] = (CodegenInstr){CG_OP_HALT, 0};
    p.code_len = 7;
    assert(codegen_validate(&p) == AGI_OK);
    CodegenInputs in = {{2.0f, 3.0f}, 2};
    CodegenOutputs out = {{0}, 0};
    assert(codegen_interpret(&p, &in, &out, 1000) == AGI_OK);
    assert(out.count == 1 && feq(out.values[0], 20.0f, 0.001f));

    /* validator rejects out-of-range jump target */
    CodegenProgram bad;
    codegen_program_init(&bad, "test-codegen-2");
    bad.code[0] = (CodegenInstr){CG_OP_JMP, 99};
    bad.code_len = 1;
    assert(codegen_validate(&bad) == AGI_ERR_INVALID);

    /* validator rejects bad constant index */
    bad.code[0] = (CodegenInstr){CG_OP_PUSH_CONST, 0};
    bad.const_count = 0;
    assert(codegen_validate(&bad) == AGI_ERR_INVALID);

    /* step budget stops an infinite loop */
    CodegenProgram loop;
    codegen_program_init(&loop, "test-codegen-3");
    loop.code[0] = (CodegenInstr){CG_OP_JMP, 0};
    loop.code_len = 1;
    CodegenOutputs out2 = {{0}, 0};
    assert(codegen_interpret(&loop, &in, &out2, 100) == AGI_ERR_STATE);

    /* missing experiment_id is refused (no record, no run) */
    CodegenProgram noid;
    codegen_program_init(&noid, "");
    noid.code[0] = (CodegenInstr){CG_OP_HALT, 0};
    noid.code_len = 1;
    assert(codegen_interpret(&noid, &in, &out2, 100) == AGI_ERR_INVALID);

    /* ACC_READ reads a real accumulator */
    assert(accumulator_create("cgtest", 0.0f, 0.0f, -100.0f, 100.0f) == AGI_OK);
    accumulator_add("cgtest", 7.5f);
    CodegenProgram acc;
    codegen_program_init(&acc, "test-codegen-4");
    strcpy(acc.strings[0], "cgtest");
    acc.string_count = 1;
    acc.code[0] = (CodegenInstr){CG_OP_ACC_READ, 0};
    acc.code[1] = (CodegenInstr){CG_OP_EMIT, 0};
    acc.code[2] = (CodegenInstr){CG_OP_HALT, 0};
    acc.code_len = 3;
    CodegenOutputs out3 = {{0}, 0};
    assert(codegen_interpret(&acc, &in, &out3, 100) == AGI_OK);
    assert(out3.count == 1 && feq(out3.values[0], 7.5f, 0.001f));

    /* KG ops wired to the kg_* core (issue #11 closed):
     * strings[arg] = "subject|predicate|object". */
    CodegenProgram kg;
    codegen_program_init(&kg, "test-codegen-5");
    strcpy(kg.strings[0], "alice|knows|bob");
    strcpy(kg.strings[1], "alice|knows|");
    strcpy(kg.strings[2], "alice|knows|carol");
    kg.string_count = 3;
    kg.code[0] = (CodegenInstr){CG_OP_KG_ASSERT, 0};
    kg.code[1] = (CodegenInstr){CG_OP_EMIT, 0};
    kg.code[2] = (CodegenInstr){CG_OP_KG_QUERY, 1};   /* wildcard object */
    kg.code[3] = (CodegenInstr){CG_OP_EMIT, 0};
    kg.code[4] = (CodegenInstr){CG_OP_KG_QUERY, 2};   /* no such triple */
    kg.code[5] = (CodegenInstr){CG_OP_EMIT, 0};
    kg.code[6] = (CodegenInstr){CG_OP_HALT, 0};
    kg.code_len = 7;
    assert(codegen_validate(&kg) == AGI_OK);
    CodegenOutputs out_kg = {{0}, 0};
    assert(codegen_interpret(&kg, &in, &out_kg, 100) == AGI_OK);
    assert(out_kg.count == 3);
    assert(feq(out_kg.values[0], 1.0f, 0.001f));   /* assert ok */
    assert(feq(out_kg.values[1], 1.0f, 0.001f));   /* query hit */
    assert(feq(out_kg.values[2], 0.0f, 0.001f));   /* query miss */

    /* Malformed specs are errors, never faked results. */
    CodegenProgram kg_bad;
    codegen_program_init(&kg_bad, "test-codegen-5b");
    strcpy(kg_bad.strings[0], "|knows|bob");       /* empty subject */
    strcpy(kg_bad.strings[1], "alice|knows|");     /* assert: empty object */
    strcpy(kg_bad.strings[2], "no-separators");
    kg_bad.string_count = 3;
    kg_bad.code[0] = (CodegenInstr){CG_OP_KG_QUERY, 0};
    kg_bad.code[1] = (CodegenInstr){CG_OP_HALT, 0};
    kg_bad.code_len = 2;
    assert(codegen_interpret(&kg_bad, &in, &out_kg, 100) == AGI_ERR_INVALID);
    kg_bad.code[0] = (CodegenInstr){CG_OP_KG_ASSERT, 1};
    assert(codegen_interpret(&kg_bad, &in, &out_kg, 100) == AGI_ERR_INVALID);
    kg_bad.code[0] = (CodegenInstr){CG_OP_KG_QUERY, 2};
    assert(codegen_interpret(&kg_bad, &in, &out_kg, 100) == AGI_ERR_INVALID);
    /* KG op with out-of-range string arg fails validation. */
    kg_bad.code[0] = (CodegenInstr){CG_OP_KG_QUERY, 9};
    assert(codegen_validate(&kg_bad) == AGI_ERR_INVALID);

    /* division by zero is an error, not infinity */
    CodegenProgram div;
    codegen_program_init(&div, "test-codegen-6");
    div.constants[0] = 1.0f;
    div.constants[1] = 0.0f;
    div.const_count = 2;
    div.code[0] = (CodegenInstr){CG_OP_PUSH_CONST, 0};
    div.code[1] = (CodegenInstr){CG_OP_PUSH_CONST, 1};
    div.code[2] = (CodegenInstr){CG_OP_DIV, 0};
    div.code[3] = (CodegenInstr){CG_OP_HALT, 0};
    div.code_len = 4;
    assert(codegen_interpret(&div, &in, &out3, 100) == AGI_ERR_INVALID);

    printf("test_codegen: OK\n");
    return 0;
}
