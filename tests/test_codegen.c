#include "code_generation.h"
#include "accumulators.h"
#include "tests/kg_seed_accepted.h"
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
     * strings[arg] = "subject|predicate|object". Truth hardening:
     * KG_QUERY pushes 1.0 only for an ACCEPTED match, so seed one
     * through the v2 loader; the KG_ASSERT below adds a PROPOSED
     * twin, which alone would abstain. */
    {
        Assertion seed;
        memset(&seed, 0, sizeof(seed));
        strcpy(seed.subject, "alice");
        strcpy(seed.predicate, "knows");
        strcpy(seed.object, "bob");
        seed.category = ASSERT_TESTIMONIAL;
        seed.source_type = SRC_USER_TEACH;
        strcpy(seed.source_id, "fixture");
        strcpy(seed.method, "fixture");
        seed.episode_id = -1;
        seed.confidence = 0.9f;
        seed.supersedes_id = -1;
        seed.retracts_id = -1;
        assert(kg_seed_accepted(&seed) > 0);
    }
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
    assert(feq(out_kg.values[1], 1.0f, 0.001f));   /* ACCEPTED hit */
    assert(feq(out_kg.values[2], 0.0f, 0.001f));   /* query miss */

    /* PROPOSED-only match abstains: unknown is not true, not false. */
    assert(kg_add("alice", "knows", "dave") == 0);
    CodegenProgram kg_prop;
    codegen_program_init(&kg_prop, "test-codegen-5c");
    strcpy(kg_prop.strings[0], "alice|knows|dave");
    kg_prop.string_count = 1;
    kg_prop.code[0] = (CodegenInstr){CG_OP_KG_QUERY, 0};
    kg_prop.code[1] = (CodegenInstr){CG_OP_EMIT, 0};
    kg_prop.code[2] = (CodegenInstr){CG_OP_HALT, 0};
    kg_prop.code_len = 3;
    CodegenOutputs out_prop = {{0}, 0};
    assert(codegen_interpret(&kg_prop, &in, &out_prop, 100) ==
           AGI_ERR_NOT_FOUND);
    assert(out_prop.count == 0);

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

    /* builder primitives: dedup, checked append, untouched on failure */
    CodegenProgram built;
    codegen_program_init(&built, "test-codegen-builder");
    int idx = -1;
    assert(codegen_program_add_constant(&built, 2.5f, &idx) == AGI_OK);
    assert(idx == 0 && built.const_count == 1);
    assert(codegen_program_add_constant(&built, 2.5f, &idx) == AGI_OK);
    assert(idx == 0 && built.const_count == 1);          /* deduplicated */
    assert(codegen_program_add_constant(&built, -0.0f, &idx) == AGI_OK);
    assert(idx == 1 && built.const_count == 2);          /* -0.0f is distinct */
    assert(codegen_program_add_constant(&built, NAN, &idx) == AGI_ERR_INVALID);
    assert(built.const_count == 2);
    assert(codegen_program_add_string(&built, "alice|knows|bob", &idx) == AGI_OK);
    assert(idx == 0 && built.string_count == 1);
    assert(codegen_program_add_string(&built, "alice|knows|bob", &idx) == AGI_OK);
    assert(idx == 0 && built.string_count == 1);
    assert(codegen_program_add_string(
               &built, "this-string-is-far-too-long-for-the-table", &idx) ==
           AGI_ERR_INVALID);
    assert(built.string_count == 1);
    assert(codegen_program_append(&built, CG_OP_PUSH_CONST, 0) == AGI_OK);
    assert(codegen_program_append(&built, CG_OP_EMIT, 0) == AGI_OK);
    assert(codegen_program_append(&built, CG_OP_HALT, 0) == AGI_OK);
    assert(built.code_len == 3);
    assert(codegen_validate(&built) == AGI_OK);
    assert(codegen_program_append(&built, CG_OP_PUSH_CONST, 9) == AGI_ERR_INVALID);
    assert(codegen_program_append(&built, CG_OP_ADD, 1) == AGI_ERR_INVALID);
    assert(codegen_program_append(&built, (CodegenOp)99, 0) == AGI_ERR_INVALID);
    assert(built.code_len == 3);                         /* untouched */
    built.code_len = CODEGEN_MAX_CODE;
    assert(codegen_program_append(&built, CG_OP_NOP, 0) == AGI_ERR_FULL);

    /* search synthesizes (a + b) * c from examples alone */
    CodegenExample mul_examples[3] = {
        {{{2.0f, 3.0f, 4.0f}, 3}, 20.0f},
        {{{1.0f, 1.0f, 5.0f}, 3}, 10.0f},
        {{{0.0f, 7.0f, 2.0f}, 3}, 14.0f},
    };
    CodegenSearchConfig search_cfg = {3, NULL, 0, 5, 100000, 0.001f,
                                      CODEGEN_SEARCH_ADD | CODEGEN_SEARCH_MUL};
    CodegenProgram found;
    CodegenSearchStats search_stats;
    assert(codegen_search_arithmetic("test-search-1", mul_examples, 3,
                                     &search_cfg, &found, &search_stats) ==
           AGI_OK);
    assert(search_stats.found_body_len == 5);
    assert(search_stats.budget_exhausted == 0);
    assert(search_stats.candidates_examined >=
           search_stats.candidates_evaluated);
    assert(found.code_len == 7);                         /* body + EMIT + HALT */
    assert(found.const_count == 0);
    assert(strcmp(found.experiment_id, "test-search-1") == 0);
    assert(codegen_validate(&found) == AGI_OK);
    CodegenInputs in3 = {{2.0f, 3.0f, 4.0f}, 3};
    CodegenOutputs out_found = {{0}, 0};
    assert(codegen_interpret(&found, &in3, &out_found, 100) == AGI_OK);
    assert(out_found.count == 1 && feq(out_found.values[0], 20.0f, 0.001f));
    /* deterministic: identical search, identical program and stats */
    CodegenProgram found2;
    CodegenSearchStats search_stats2;
    assert(codegen_search_arithmetic("test-search-1", mul_examples, 3,
                                     &search_cfg, &found2, &search_stats2) ==
           AGI_OK);
    assert(memcmp(&found, &found2, sizeof(found)) == 0);
    assert(search_stats.candidates_examined ==
           search_stats2.candidates_examined);

    /* search uses supplied constants and drops the ones it does not use */
    float search_consts[3] = {99.0f, 2.0f, 1.0f};
    CodegenExample lin_examples[3] = {
        {{{0.0f}, 1}, 1.0f},
        {{{1.0f}, 1}, 3.0f},
        {{{2.0f}, 1}, 5.0f},
    };
    CodegenSearchConfig lin_cfg = {1, search_consts, 3, 5, 100000, 0.001f,
                                   CODEGEN_SEARCH_ADD | CODEGEN_SEARCH_MUL};
    assert(codegen_search_arithmetic("test-search-2", lin_examples, 3,
                                     &lin_cfg, &found, &search_stats) ==
           AGI_OK);
    assert(found.const_count >= 1 && found.const_count < 3);
    for (int i = 0; i < found.const_count; i++) {
        assert(found.constants[i] != 99.0f);             /* unused, dropped */
    }
    CodegenInputs in1 = {{4.0f}, 1};
    assert(codegen_interpret(&found, &in1, &out_found, 100) == AGI_OK);
    assert(out_found.count == 1 && feq(out_found.values[0], 9.0f, 0.001f));

    /* division by zero fails candidates, not the search */
    float zero_const[1] = {0.0f};
    CodegenExample div_examples[2] = {
        {{{6.0f, 3.0f}, 2}, 2.0f},
        {{{8.0f, 2.0f}, 2}, 4.0f},
    };
    CodegenSearchConfig div_cfg = {2, zero_const, 1, 3, 100000, 0.001f,
                                   CODEGEN_SEARCH_DIV};
    assert(codegen_search_arithmetic("test-search-3", div_examples, 2,
                                     &div_cfg, &found, &search_stats) ==
           AGI_OK);
    assert(search_stats.found_body_len == 3);

    /* NEG and CMP_LT are searchable ops */
    CodegenExample neg_examples[2] = {
        {{{3.0f}, 1}, -3.0f},
        {{{-2.0f}, 1}, 2.0f},
    };
    CodegenSearchConfig neg_cfg = {1, NULL, 0, 2, 1000, 0.001f,
                                   CODEGEN_SEARCH_NEG};
    assert(codegen_search_arithmetic("test-search-4", neg_examples, 2,
                                     &neg_cfg, &found, NULL) == AGI_OK);
    CodegenExample lt_examples[2] = {
        {{{1.0f, 2.0f}, 2}, 1.0f},
        {{{2.0f, 1.0f}, 2}, 0.0f},
    };
    CodegenSearchConfig lt_cfg = {2, NULL, 0, 3, 1000, 0.001f,
                                  CODEGEN_SEARCH_CMP_LT};
    assert(codegen_search_arithmetic("test-search-5", lt_examples, 2,
                                     &lt_cfg, &found, NULL) == AGI_OK);

    /* no fit in the space: NOT_FOUND, out untouched, budget not blamed */
    CodegenExample hard_examples[1] = {{{{1.0f}, 1}, 101.0f}};
    CodegenSearchConfig hard_cfg = {1, NULL, 0, 3, 100000, 0.001f,
                                    CODEGEN_SEARCH_ADD};
    codegen_program_init(&found, "sentinel");
    found.code_len = 42;
    assert(codegen_search_arithmetic("test-search-6", hard_examples, 1,
                                     &hard_cfg, &found, &search_stats) ==
           AGI_ERR_NOT_FOUND);
    assert(found.code_len == 42);                        /* untouched */
    assert(search_stats.found_body_len == 0);
    assert(search_stats.budget_exhausted == 0);

    /* candidate budget stops the search and says so */
    CodegenSearchConfig tiny_cfg = {3, NULL, 0, 5, 1, 0.001f,
                                    CODEGEN_SEARCH_ADD | CODEGEN_SEARCH_MUL};
    assert(codegen_search_arithmetic("test-search-7", mul_examples, 3,
                                     &tiny_cfg, &found, &search_stats) ==
           AGI_ERR_NOT_FOUND);
    assert(search_stats.candidates_examined == 1);
    assert(search_stats.budget_exhausted == 1);
    assert(found.code_len == 42);                        /* untouched */

    /* invalid searches reject with out and stats untouched */
    CodegenSearchStats sentinel_stats = {-1, -2, -3, -4, -5};
    search_stats = sentinel_stats;
    assert(codegen_search_arithmetic("", mul_examples, 3, &search_cfg,
                                     &found, &search_stats) ==
           AGI_ERR_INVALID);                             /* no record, no search */
    CodegenSearchConfig bad_cfg = search_cfg;
    bad_cfg.op_mask = 0;
    assert(codegen_search_arithmetic("test-search-8", mul_examples, 3,
                                     &bad_cfg, &found, &search_stats) ==
           AGI_ERR_INVALID);
    bad_cfg = search_cfg;
    bad_cfg.op_mask = 1u << 20;                          /* no side-effect ops */
    assert(codegen_search_arithmetic("test-search-8", mul_examples, 3,
                                     &bad_cfg, &found, &search_stats) ==
           AGI_ERR_INVALID);
    bad_cfg = search_cfg;
    bad_cfg.tolerance = -1.0f;
    assert(codegen_search_arithmetic("test-search-8", mul_examples, 3,
                                     &bad_cfg, &found, &search_stats) ==
           AGI_ERR_INVALID);
    bad_cfg = search_cfg;
    bad_cfg.max_body_len = CODEGEN_SEARCH_MAX_BODY + 1;
    assert(codegen_search_arithmetic("test-search-8", mul_examples, 3,
                                     &bad_cfg, &found, &search_stats) ==
           AGI_ERR_INVALID);
    CodegenExample nan_examples[1] = {{{{1.0f, 2.0f, 3.0f}, 3}, NAN}};
    assert(codegen_search_arithmetic("test-search-8", nan_examples, 1,
                                     &search_cfg, &found, &search_stats) ==
           AGI_ERR_INVALID);
    CodegenExample mismatched[1] = {{{{1.0f, 2.0f}, 2}, 3.0f}};
    assert(codegen_search_arithmetic("test-search-8", mismatched, 1,
                                     &search_cfg, &found, &search_stats) ==
           AGI_ERR_INVALID);
    assert(found.code_len == 42);
    assert(memcmp(&search_stats, &sentinel_stats, sizeof(search_stats)) == 0);

    printf("test_codegen: OK\n");
    return 0;
}
