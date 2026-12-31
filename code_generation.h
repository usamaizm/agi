#ifndef CODE_GENERATION_H
#define CODE_GENERATION_H

/*
 * code_generation.h — stage 1 IR/interpreter plus stage 2a builder
 * and bounded arithmetic program search.
 *
 * Evolution research §16.9/§11.4. Generated programs are arrays of
 * enumerated instructions over a float stack. The capability list is
 * EMPTY: no file I/O, no network, no process control, no native code
 * emission, no executable memory. A program can compute, read
 * accumulators, query/assert knowledge-graph triples, and emit
 * output values — nothing else.
 *
 * Every program carries an experiment_id referencing its
 * schemas/experiment-record.schema.json record. codegen_interpret()
 * refuses programs without one (test harnesses pass a test id). No
 * record, no run — SELF_IMPROVEMENT.md's gates are load-bearing.
 *
 * KG ops (wired to the kg_* core once issue #11 landed):
 * strings[arg] holds "subject|predicate|object". KG_QUERY treats
 * empty predicate/object as wildcards (subject required) and
 * pushes 1.0/0.0 for existence. KG_ASSERT requires all three
 * fields and pushes 1.0 on success. Malformed specs and failed
 * adds are errors — never faked results.
 *
 * This module absorbs the compiler/compile/compiling trio, which are
 * counter-only (compile_execute fabricates output_size). Retiring
 * the trio needs the maintainer's approval and is NOT done here.
 *
 * Stage 2a adds checked builder primitives and a deterministic,
 * candidate-budgeted search over side-effect-free arithmetic stack
 * programs that fit caller-supplied examples. Fitting examples is
 * not proof of generalization; held-out evaluation remains the
 * caller's responsibility. Native codegen and assembly emission are
 * later work; stage 4 needs explicit approval for the capability
 * itself. Nothing in this file emits or executes native code.
 * Falling off the end of a program (pc == code_len) is an implicit
 * halt; jumping outside [0, code_len] is invalid.
 */

#include "module.h"
#include "error.h"
#include "port.h"
#include <stdint.h>

#define CODEGEN_MAX_CODE 256
#define CODEGEN_MAX_CONSTANTS 64
#define CODEGEN_MAX_STRINGS 16
#define CODEGEN_STRING_MAX 32
#define CODEGEN_MAX_INPUTS 16
#define CODEGEN_MAX_OUTPUTS 16
#define CODEGEN_STACK_MAX 64
#define CODEGEN_EXPERIMENT_ID_MAX 64

typedef enum {
    CG_OP_NOP = 0,
    CG_OP_PUSH_CONST,   /* arg = constant index */
    CG_OP_LOAD_INPUT,   /* arg = input index */
    CG_OP_ADD,          /* b = pop, a = pop, push a + b */
    CG_OP_SUB,          /* push a - b */
    CG_OP_MUL,          /* push a * b */
    CG_OP_DIV,          /* push a / b; b == 0 -> AGI_ERR_INVALID */
    CG_OP_NEG,          /* push -pop */
    CG_OP_CMP_LT,       /* push (a < b) ? 1 : 0 */
    CG_OP_JMP,          /* arg = target instruction index */
    CG_OP_JZ,           /* pop; if == 0 jump to arg */
    CG_OP_EMIT,         /* pop -> outputs */
    CG_OP_ACC_READ,     /* arg = string index (accumulator name); push value */
    CG_OP_KG_QUERY,     /* arg = string index "s|p|o"; push 1.0 only on ACCEPTED match, 0.0 on none/retracted, abstain (error) on PROPOSED-only */
    CG_OP_KG_ASSERT,    /* arg = string index "s|p|o"; all fields required */
    CG_OP_HALT
} CodegenOp;

typedef struct {
    CodegenOp op;
    int arg;
} CodegenInstr;

typedef struct {
    CodegenInstr code[CODEGEN_MAX_CODE];
    int code_len;
    float constants[CODEGEN_MAX_CONSTANTS];
    int const_count;
    char strings[CODEGEN_MAX_STRINGS][CODEGEN_STRING_MAX];
    int string_count;
    char experiment_id[CODEGEN_EXPERIMENT_ID_MAX];
    char target_arch[32];   /* arch_name() at build time; stage 1 is arch-independent */
} CodegenProgram;

typedef struct {
    float values[CODEGEN_MAX_INPUTS];
    int count;
} CodegenInputs;

typedef struct {
    float values[CODEGEN_MAX_OUTPUTS];
    int count;
} CodegenOutputs;

typedef struct {
    long programs_validated;
    long programs_rejected;
    long programs_interpreted;
    long steps_executed;
    long budget_exhaustions;
    long run_count;
} CodeGenerationState;

void code_generation_init(void* state);
void code_generation_run(void* state);
void code_generation_cleanup(void* state);

void codegen_program_init(CodegenProgram* p, const char* experiment_id);
agi_status codegen_validate(const CodegenProgram* p);
agi_status codegen_interpret(const CodegenProgram* p, const CodegenInputs* in,
                             CodegenOutputs* out, long step_budget);

/* Checked builder primitives. Constants and strings are deduplicated
 * (constants by exact bit pattern, so -0.0f and 0.0f stay distinct).
 * codegen_program_append() rejects out-of-range arguments and a
 * nonzero arg on no-argument ops; jump targets may name a future
 * instruction, so codegen_validate() remains the final authority.
 * On failure the program (and *index_out, when given) is untouched. */
agi_status codegen_program_add_constant(CodegenProgram* p, float value,
                                        int* index_out);
agi_status codegen_program_add_string(CodegenProgram* p, const char* value,
                                      int* index_out);
agi_status codegen_program_append(CodegenProgram* p, CodegenOp op, int arg);

/* Bounded arithmetic program search (stage 2a). The search space is
 * stack programs (RPN) over LOAD_INPUT terminals, caller-supplied
 * constants, and the masked arithmetic ops below — never ACC_READ,
 * KG_QUERY, or KG_ASSERT, so searching has no side effects and does
 * not touch module counters. Candidates are enumerated by increasing
 * body length, then lexicographically (inputs, constants, then ops in
 * mask-bit order), so the first fit is the shortest, and the result
 * is deterministic for identical inputs. A found body is emitted
 * with EMIT + HALT appended and only the constants it actually uses.
 *
 * Returns AGI_OK with *out filled on a fit, AGI_ERR_NOT_FOUND when
 * the space or the candidate budget is exhausted (*out untouched;
 * stats distinguish the two), and AGI_ERR_INVALID on bad arguments
 * (*out and *stats untouched). stats may be NULL. The experiment_id
 * gate applies exactly as in codegen_interpret(): no record, no
 * search. */
#define CODEGEN_SEARCH_MAX_EXAMPLES 16
#define CODEGEN_SEARCH_MAX_BODY 9
#define CODEGEN_SEARCH_MAX_CANDIDATES 5000000L

typedef enum {
    CODEGEN_SEARCH_ADD    = 1u << 0,
    CODEGEN_SEARCH_SUB    = 1u << 1,
    CODEGEN_SEARCH_MUL    = 1u << 2,
    CODEGEN_SEARCH_DIV    = 1u << 3,
    CODEGEN_SEARCH_NEG    = 1u << 4,
    CODEGEN_SEARCH_CMP_LT = 1u << 5
} CodegenSearchOpMask;

#define CODEGEN_SEARCH_ALL_OPS \
    (CODEGEN_SEARCH_ADD | CODEGEN_SEARCH_SUB | CODEGEN_SEARCH_MUL | \
     CODEGEN_SEARCH_DIV | CODEGEN_SEARCH_NEG | CODEGEN_SEARCH_CMP_LT)

typedef struct {
    CodegenInputs inputs;   /* inputs.count must equal config.input_count */
    float expected;         /* the single EMIT value the program must produce */
} CodegenExample;

typedef struct {
    int input_count;            /* 1..CODEGEN_MAX_INPUTS */
    const float* constants;     /* may be NULL when const_count == 0 */
    int const_count;            /* 0..CODEGEN_MAX_CONSTANTS, all finite */
    int max_body_len;           /* 1..CODEGEN_SEARCH_MAX_BODY, before EMIT/HALT */
    long max_candidates;        /* 1..CODEGEN_SEARCH_MAX_CANDIDATES */
    float tolerance;            /* absolute, finite, >= 0 */
    uint32_t op_mask;           /* nonzero subset of CODEGEN_SEARCH_ALL_OPS */
} CodegenSearchConfig;

typedef struct {
    long candidates_examined;   /* sequences considered, incl. stack-invalid */
    long candidates_evaluated;  /* stack-valid candidates run on >= 1 example */
    long examples_evaluated;    /* example runs attempted, incl. failures */
    int found_body_len;         /* body length of the fit, 0 when none */
    int budget_exhausted;       /* 1 when max_candidates stopped the search */
} CodegenSearchStats;

agi_status codegen_search_arithmetic(const char* experiment_id,
                                     const CodegenExample* examples,
                                     int example_count,
                                     const CodegenSearchConfig* config,
                                     CodegenProgram* out,
                                     CodegenSearchStats* stats);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against code-generation counters. Every total must
 * match current state exactly; a report claiming
 * different validation/interpretation results rejects
 * untouched. Nothing validates or interprets by message,
 * and the experiment-id gate is unchanged. */
typedef struct {
    int64_t programs_validated;
    int64_t programs_rejected;
    int64_t programs_interpreted;
    int64_t steps_executed;
    int64_t budget_exhaustions;
    int64_t run_count;
} CodeGenerationReportMsg;

/* Real handler (dummy-handler tranche 42): MSG_NOTIFY
 * CodeGenerationReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int code_generation_handle_message(const Message* msg);

/* Handler deepening tranche 2: MSG_REQUEST command envelope with
 * a bounded program spec (<=16 instructions, <=4 constants,
 * <=4 inputs; no strings, so accumulator/KG ops reject in
 * validation). VALIDATE and INTERPRET invoke the explicit
 * codegen paths; the experiment-id gate is unchanged (empty id
 * rejects) and INTERPRET replies with output count and first
 * output. No native code is emitted or executed. Remote-origin
 * commands reject; MSG_NOTIFY report-sync retained. */
#define CODEGEN_COMMAND_MAX_CODE 16
#define CODEGEN_COMMAND_MAX_VALUES 4
typedef enum { CODEGEN_COMMAND_VALIDATE = 1,
               CODEGEN_COMMAND_INTERPRET } CodegenCommand;
typedef struct {
    int command;
    int code_len;
    int const_count;
    int input_count;
    int step_budget;   /* INTERPRET only, > 0 */
    float constants[CODEGEN_COMMAND_MAX_VALUES];
    float inputs[CODEGEN_COMMAND_MAX_VALUES];
    int8_t ops[CODEGEN_COMMAND_MAX_CODE];
    int8_t args[CODEGEN_COMMAND_MAX_CODE];
    char experiment_id[48];
} CodegenCommandMsg;
typedef struct {
    int command;
    int result;        /* INTERPRET: output count */
    int64_t value;     /* steps_executed total after the command */
    float value_f;     /* first output, 0 when none */
    char text[64];
} CodegenCommandReplyMsg;

CodeGenerationState* code_generation_module_state(void);
Module* code_generation_module(void);

#endif
