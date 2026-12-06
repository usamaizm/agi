#include "code_generation.h"
#include "accumulators.h"
#include "arch.h"
#include "knowledge_graph.h"
#include <stdlib.h>
#include <string.h>

static CodeGenerationState state = {0};

void code_generation_init(void* state_ptr) {
    CodeGenerationState* s = (CodeGenerationState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(CodeGenerationState));
}

void code_generation_run(void* state_ptr) {
    CodeGenerationState* s = (CodeGenerationState*)state_ptr;
    if (!s) return;
    s->run_count++;   /* interpretation is on-demand; nothing periodic */
}

void code_generation_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void codegen_program_init(CodegenProgram* p, const char* experiment_id) {
    if (!p) return;
    memset(p, 0, sizeof(*p));
    if (experiment_id) {
        strncpy(p->experiment_id, experiment_id, sizeof(p->experiment_id) - 1);
        p->experiment_id[sizeof(p->experiment_id) - 1] = '\0';
    }
    strncpy(p->target_arch, arch_name(), sizeof(p->target_arch) - 1);
    p->target_arch[sizeof(p->target_arch) - 1] = '\0';
}

agi_status codegen_validate(const CodegenProgram* p) {
    if (!p) return AGI_REPORT(AGI_ERR_INVALID, "codegen_validate: NULL program");
    if (p->code_len < 1 || p->code_len > CODEGEN_MAX_CODE ||
        p->const_count < 0 || p->const_count > CODEGEN_MAX_CONSTANTS ||
        p->string_count < 0 || p->string_count > CODEGEN_MAX_STRINGS) {
        state.programs_rejected++;
        return AGI_REPORT(AGI_ERR_INVALID, "codegen_validate: size out of range");
    }
    for (int i = 0; i < p->code_len; i++) {
        CodegenInstr instr = p->code[i];
        int ok = 1;
        switch (instr.op) {
            case CG_OP_PUSH_CONST:
                ok = instr.arg >= 0 && instr.arg < p->const_count;
                break;
            case CG_OP_LOAD_INPUT:
                ok = instr.arg >= 0 && instr.arg < CODEGEN_MAX_INPUTS;
                break;
            case CG_OP_JMP:
            case CG_OP_JZ:
                ok = instr.arg >= 0 && instr.arg < p->code_len;
                break;
            case CG_OP_ACC_READ:
            case CG_OP_KG_QUERY:
            case CG_OP_KG_ASSERT:
                ok = instr.arg >= 0 && instr.arg < p->string_count;
                break;
            case CG_OP_NOP:
            case CG_OP_ADD:
            case CG_OP_SUB:
            case CG_OP_MUL:
            case CG_OP_DIV:
            case CG_OP_NEG:
            case CG_OP_CMP_LT:
            case CG_OP_EMIT:
            case CG_OP_HALT:
                ok = 1;
                break;
            default:
                ok = 0;
                break;
        }
        if (!ok) {
            state.programs_rejected++;
            return AGI_REPORT(AGI_ERR_INVALID, "codegen_validate: bad instruction or argument");
        }
    }
    state.programs_validated++;
    return AGI_OK;
}

static agi_status stack_push(float* stack, int* sp, float value) {
    if (*sp >= CODEGEN_STACK_MAX) {
        return AGI_REPORT(AGI_ERR_FULL, "codegen_interpret: stack overflow");
    }
    stack[(*sp)++] = value;
    return AGI_OK;
}

static agi_status stack_pop(float* stack, int* sp, float* value_out) {
    if (*sp <= 0) {
        return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: stack underflow");
    }
    *value_out = stack[--(*sp)];
    return AGI_OK;
}

/* Split a "subject|predicate|object" spec into its three fields.
 * Exactly two separators are required; fields may be empty (the
 * caller decides whether empty is a wildcard or an error).
 * Returns 0 on success, -1 on a malformed spec. */
static int parse_triple(const char* spec, char* s, char* pred, char* o, size_t cap) {
    const char* first = strchr(spec, '|');
    if (!first) return -1;
    const char* second = strchr(first + 1, '|');
    if (!second || strchr(second + 1, '|')) return -1;
    size_t ns = (size_t)(first - spec);
    size_t np = (size_t)(second - (first + 1));
    size_t no = strlen(second + 1);
    if (ns >= cap || np >= cap || no >= cap) return -1;
    memcpy(s, spec, ns);         s[ns] = '\0';
    memcpy(pred, first + 1, np); pred[np] = '\0';
    memcpy(o, second + 1, no);   o[no] = '\0';
    return 0;
}

agi_status codegen_interpret(const CodegenProgram* p, const CodegenInputs* in,
                             CodegenOutputs* out, long step_budget) {
    if (!p || !in || !out) {
        return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: NULL argument");
    }
    if (p->experiment_id[0] == '\0') {
        return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: no experiment_id (no record, no run)");
    }
    if (step_budget <= 0) {
        return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: step_budget must be > 0");
    }
    if (in->count < 0 || in->count > CODEGEN_MAX_INPUTS) {
        return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: input count out of range");
    }
    agi_status st = codegen_validate(p);
    if (st != AGI_OK) return st;

    out->count = 0;
    float stack[CODEGEN_STACK_MAX];
    int sp = 0;
    int pc = 0;
    long steps = 0;
    while (pc < p->code_len) {
        if (steps >= step_budget) {
            state.budget_exhaustions++;
            return AGI_REPORT(AGI_ERR_STATE, "codegen_interpret: step budget exhausted");
        }
        CodegenInstr instr = p->code[pc];
        steps++;
        state.steps_executed++;
        int next_pc = pc + 1;
        float a, b;
        switch (instr.op) {
            case CG_OP_NOP:
                break;
            case CG_OP_PUSH_CONST:
                st = stack_push(stack, &sp, p->constants[instr.arg]);
                if (st != AGI_OK) return st;
                break;
            case CG_OP_LOAD_INPUT:
                if (instr.arg >= in->count) {
                    return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: input index beyond supplied inputs");
                }
                st = stack_push(stack, &sp, in->values[instr.arg]);
                if (st != AGI_OK) return st;
                break;
            case CG_OP_ADD:
            case CG_OP_SUB:
            case CG_OP_MUL:
            case CG_OP_DIV:
            case CG_OP_CMP_LT:
                st = stack_pop(stack, &sp, &b);
                if (st != AGI_OK) return st;
                st = stack_pop(stack, &sp, &a);
                if (st != AGI_OK) return st;
                if (instr.op == CG_OP_ADD) a = a + b;
                else if (instr.op == CG_OP_SUB) a = a - b;
                else if (instr.op == CG_OP_MUL) a = a * b;
                else if (instr.op == CG_OP_DIV) {
                    if (b == 0.0f) {
                        return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: division by zero");
                    }
                    a = a / b;
                } else {
                    a = (a < b) ? 1.0f : 0.0f;
                }
                st = stack_push(stack, &sp, a);
                if (st != AGI_OK) return st;
                break;
            case CG_OP_NEG:
                st = stack_pop(stack, &sp, &a);
                if (st != AGI_OK) return st;
                st = stack_push(stack, &sp, -a);
                if (st != AGI_OK) return st;
                break;
            case CG_OP_JMP:
                next_pc = instr.arg;
                break;
            case CG_OP_JZ:
                st = stack_pop(stack, &sp, &a);
                if (st != AGI_OK) return st;
                if (a == 0.0f) next_pc = instr.arg;
                break;
            case CG_OP_EMIT:
                st = stack_pop(stack, &sp, &a);
                if (st != AGI_OK) return st;
                if (out->count >= CODEGEN_MAX_OUTPUTS) {
                    return AGI_REPORT(AGI_ERR_FULL, "codegen_interpret: output table full");
                }
                out->values[out->count++] = a;
                break;
            case CG_OP_ACC_READ:
                st = stack_push(stack, &sp, accumulator_get(p->strings[instr.arg]));
                if (st != AGI_OK) return st;
                break;
            case CG_OP_KG_QUERY: {
                /* strings[arg] = "subject|predicate|object"; empty
                 * predicate/object are wildcards, subject is
                 * required (kg_query requires it). Pushes 1.0 when
                 * a matching triple exists, else 0.0. */
                char s[CODEGEN_STRING_MAX], pred[CODEGEN_STRING_MAX], o[CODEGEN_STRING_MAX];
                if (parse_triple(p->strings[instr.arg], s, pred, o, sizeof(s)) != 0 ||
                    s[0] == '\0') {
                    return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: bad KG_QUERY triple spec");
                }
                char* hit = kg_query(s, pred[0] ? pred : NULL, o[0] ? o : NULL);
                float exists = hit ? 1.0f : 0.0f;
                free(hit);
                st = stack_push(stack, &sp, exists);
                if (st != AGI_OK) return st;
                break;
            }
            case CG_OP_KG_ASSERT: {
                /* All three fields required; pushes 1.0 on success.
                 * A failed kg_add is an error, never a faked 0. */
                char s[CODEGEN_STRING_MAX], pred[CODEGEN_STRING_MAX], o[CODEGEN_STRING_MAX];
                if (parse_triple(p->strings[instr.arg], s, pred, o, sizeof(s)) != 0 ||
                    s[0] == '\0' || pred[0] == '\0' || o[0] == '\0') {
                    return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: bad KG_ASSERT triple spec");
                }
                if (kg_add(s, pred, o) != 0) {
                    return AGI_REPORT(AGI_ERR_STATE, "codegen_interpret: kg_add failed");
                }
                st = stack_push(stack, &sp, 1.0f);
                if (st != AGI_OK) return st;
                break;
            }
            case CG_OP_HALT:
                state.programs_interpreted++;
                return AGI_OK;
            default:
                return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: unknown opcode");
        }
        pc = next_pc;
    }
    state.programs_interpreted++;
    return AGI_OK;   /* fell off the end: implicit halt */
}

CodeGenerationState* code_generation_module_state(void) {
    return &state;
}

Module* code_generation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "code_generation", &state, code_generation_init, code_generation_run, code_generation_cleanup);
    }
    return &m;
}
