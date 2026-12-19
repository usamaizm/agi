#ifndef CODE_GENERATION_H
#define CODE_GENERATION_H

/*
 * code_generation.h — stage 1: IR, validator, step-budgeted interpreter.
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
 * Stages 2+ (program search, native codegen, assembly emission) are
 * separate, later work; stage 4 needs explicit approval for the
 * capability itself. Nothing in this file emits or executes native
 * code. Falling off the end of a program (pc == code_len) is an
 * implicit halt; jumping outside [0, code_len] is invalid.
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
    CG_OP_KG_QUERY,     /* arg = string index "s|p|o"; push 1.0/0.0 existence */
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

CodeGenerationState* code_generation_module_state(void);
Module* code_generation_module(void);

#endif
