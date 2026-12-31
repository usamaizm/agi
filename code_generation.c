#include "code_generation.h"
#include "protocols.h"
#include "memory_safety.h"
#include "accumulators.h"
#include "arch.h"
#include "knowledge_graph.h"
#include <math.h>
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
    code_generation_init(state_ptr);
}

void codegen_program_init(CodegenProgram* p, const char* experiment_id) {
    if (!p) return;
    memset(p, 0, sizeof(*p));
    if (experiment_id &&
        strlen(experiment_id) < sizeof(p->experiment_id)) {
        safe_strcpy(p->experiment_id, experiment_id, sizeof(p->experiment_id));
    }
    /* Oversize id stays empty: refused at interpret time
     * instead of truncating into another experiment. */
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
    for (int i = 0; i < p->const_count; i++) {
        if (!isfinite(p->constants[i])) {
            state.programs_rejected++;
            return AGI_REPORT(AGI_ERR_INVALID, "codegen_validate: non-finite constant");
        }
    }
    if (!memchr(p->experiment_id, '\0', sizeof(p->experiment_id)) ||
        !memchr(p->target_arch, '\0', sizeof(p->target_arch))) {
        state.programs_rejected++;
        return AGI_REPORT(AGI_ERR_INVALID, "codegen_validate: unterminated id/arch");
    }
    for (int i = 0; i < p->string_count; i++) {
        if (!memchr(p->strings[i], '\0', sizeof(p->strings[i]))) {
            state.programs_rejected++;
            return AGI_REPORT(AGI_ERR_INVALID, "codegen_validate: unterminated string");
        }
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
    for (int i = 0; i < in->count; i++) {
        if (!isfinite(in->values[i])) {
            return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: non-finite input");
        }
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
                if (!isfinite(a)) {
                    return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: non-finite result");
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
            case CG_OP_ACC_READ: {
                float acc_value = accumulator_get(p->strings[instr.arg]);
                if (!isfinite(acc_value)) {
                    return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: non-finite accumulator");
                }
                st = stack_push(stack, &sp, acc_value);
            }
                if (st != AGI_OK) return st;
                break;
            case CG_OP_KG_QUERY: {
                /* strings[arg] = "subject|predicate|object"; empty
                 * predicate/object are wildcards, subject is
                 * required. Truth hardening: only an ACCEPTED match
                 * pushes 1.0 (true). A PROPOSED/DISPUTED-only match
                 * is unknown, not true and not false: the program
                 * abstains with AGI_ERR_NOT_FOUND. No match, or a
                 * retracted-only match, pushes 0.0. */
                char s[CODEGEN_STRING_MAX], pred[CODEGEN_STRING_MAX], o[CODEGEN_STRING_MAX];
                if (parse_triple(p->strings[instr.arg], s, pred, o, sizeof(s)) != 0 ||
                    s[0] == '\0') {
                    return AGI_REPORT(AGI_ERR_INVALID, "codegen_interpret: bad KG_QUERY triple spec");
                }
                char* hit = kg_query_status(s, pred[0] ? pred : NULL,
                                            o[0] ? o : NULL, ASSERT_ACCEPTED);
                if (!hit) {
                    char* candidate = kg_query_status(
                        s, pred[0] ? pred : NULL, o[0] ? o : NULL, -1);
                    if (candidate) {
                        free(candidate);
                        return AGI_REPORT(AGI_ERR_NOT_FOUND,
                            "codegen_interpret: KG_QUERY match is not ACCEPTED; abstaining");
                    }
                }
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


/* Tranche 2 command helpers: padded fixed-size strings must be
 * NUL-terminated with zero padding (goal-handler precedent), and
 * replies ride MSG_RESPONSE echoing the correlation id. */
static int cmd_str_valid(const char* s, size_t cap, int allow_empty) {
    const char* end = (const char*)memchr(s, 0, cap);
    if (!end || (!allow_empty && end == s)) return 0;
    for (const char* p = end + 1; p < s + cap; ++p)
        if (*p != 0) return 0;
    return 1;
}

static void code_generation_cmd_reply(const Message* msg, const CodegenCommandReplyMsg* reply) {
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "code_generation");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
}

static int code_generation_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(CodegenCommandMsg))
        return -1;
    CodegenCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.experiment_id, sizeof(cmd.experiment_id), 0) ||
        cmd.code_len < 1 || cmd.code_len > CODEGEN_COMMAND_MAX_CODE ||
        cmd.const_count < 0 || cmd.const_count > CODEGEN_COMMAND_MAX_VALUES ||
        cmd.input_count < 0 || cmd.input_count > CODEGEN_COMMAND_MAX_VALUES)
        return -1;
    for (int i = cmd.code_len; i < CODEGEN_COMMAND_MAX_CODE; i++)
        if (cmd.ops[i] != 0 || cmd.args[i] != 0) return -1;
    for (int i = cmd.const_count; i < CODEGEN_COMMAND_MAX_VALUES; i++)
        if (cmd.constants[i] != 0.0f) return -1;
    for (int i = cmd.input_count; i < CODEGEN_COMMAND_MAX_VALUES; i++)
        if (cmd.inputs[i] != 0.0f) return -1;

    CodegenProgram program;
    codegen_program_init(&program, cmd.experiment_id);
    program.code_len = cmd.code_len;
    program.const_count = cmd.const_count;
    for (int i = 0; i < cmd.code_len; i++) {
        program.code[i].op = (CodegenOp)cmd.ops[i];
        program.code[i].arg = cmd.args[i];
    }
    for (int i = 0; i < cmd.const_count; i++)
        program.constants[i] = cmd.constants[i];

    CodegenCommandReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.command = cmd.command;
    int rc = -1;
    if (cmd.command == CODEGEN_COMMAND_VALIDATE) {
        if (cmd.step_budget != 0 || cmd.input_count != 0) return -1;
        rc = codegen_validate(&program) == AGI_OK ? 0 : -1;
    } else if (cmd.command == CODEGEN_COMMAND_INTERPRET) {
        if (cmd.step_budget <= 0 || cmd.step_budget > 100000) return -1;
        CodegenInputs in;
        CodegenOutputs out;
        memset(&in, 0, sizeof(in));
        memset(&out, 0, sizeof(out));
        in.count = cmd.input_count;
        for (int i = 0; i < cmd.input_count; i++) in.values[i] = cmd.inputs[i];
        rc = codegen_interpret(&program, &in, &out,
                               cmd.step_budget) == AGI_OK ? 0 : -1;
        reply.result = out.count;
        reply.value_f = out.count > 0 ? out.values[0] : 0.0f;
    } else {
        return -1;
    }
    reply.value = state.steps_executed;
    code_generation_cmd_reply(msg, &reply);
    return rc;
}

static int program_counts_valid(const CodegenProgram* p) {
    return p->code_len >= 0 && p->code_len <= CODEGEN_MAX_CODE &&
           p->const_count >= 0 && p->const_count <= CODEGEN_MAX_CONSTANTS &&
           p->string_count >= 0 && p->string_count <= CODEGEN_MAX_STRINGS;
}

agi_status codegen_program_add_constant(CodegenProgram* p, float value,
                                        int* index_out) {
    if (!p || !isfinite(value) || !program_counts_valid(p)) {
        return AGI_REPORT(AGI_ERR_INVALID,
                          "codegen_program_add_constant: bad argument");
    }
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    for (int i = 0; i < p->const_count; i++) {
        uint32_t existing;
        memcpy(&existing, &p->constants[i], sizeof(existing));
        if (existing == bits) {
            if (index_out) *index_out = i;
            return AGI_OK;
        }
    }
    if (p->const_count >= CODEGEN_MAX_CONSTANTS) {
        return AGI_REPORT(AGI_ERR_FULL,
                          "codegen_program_add_constant: constant table full");
    }
    p->constants[p->const_count] = value;
    if (index_out) *index_out = p->const_count;
    p->const_count++;
    return AGI_OK;
}

agi_status codegen_program_add_string(CodegenProgram* p, const char* value,
                                      int* index_out) {
    if (!p || !value || strlen(value) >= CODEGEN_STRING_MAX ||
        !program_counts_valid(p)) {
        return AGI_REPORT(AGI_ERR_INVALID,
                          "codegen_program_add_string: bad argument");
    }
    for (int i = 0; i < p->string_count; i++) {
        if (strcmp(p->strings[i], value) == 0) {
            if (index_out) *index_out = i;
            return AGI_OK;
        }
    }
    if (p->string_count >= CODEGEN_MAX_STRINGS) {
        return AGI_REPORT(AGI_ERR_FULL,
                          "codegen_program_add_string: string table full");
    }
    safe_strcpy(p->strings[p->string_count], value, sizeof(p->strings[p->string_count]));
    if (index_out) *index_out = p->string_count;
    p->string_count++;
    return AGI_OK;
}

agi_status codegen_program_append(CodegenProgram* p, CodegenOp op, int arg) {
    if (!p || !program_counts_valid(p)) {
        return AGI_REPORT(AGI_ERR_INVALID,
                          "codegen_program_append: bad program");
    }
    int ok;
    switch (op) {
        case CG_OP_PUSH_CONST:
            ok = arg >= 0 && arg < p->const_count;
            break;
        case CG_OP_LOAD_INPUT:
            ok = arg >= 0 && arg < CODEGEN_MAX_INPUTS;
            break;
        case CG_OP_JMP:
        case CG_OP_JZ:
            /* A target may name a future instruction; validate() is
             * the final authority once building is done. */
            ok = arg >= 0 && arg < CODEGEN_MAX_CODE;
            break;
        case CG_OP_ACC_READ:
        case CG_OP_KG_QUERY:
        case CG_OP_KG_ASSERT:
            ok = arg >= 0 && arg < p->string_count;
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
            ok = arg == 0;
            break;
        default:
            ok = 0;
            break;
    }
    if (!ok) {
        return AGI_REPORT(AGI_ERR_INVALID,
                          "codegen_program_append: bad op or argument");
    }
    if (p->code_len >= CODEGEN_MAX_CODE) {
        return AGI_REPORT(AGI_ERR_FULL,
                          "codegen_program_append: code table full");
    }
    p->code[p->code_len].op = op;
    p->code[p->code_len].arg = arg;
    p->code_len++;
    return AGI_OK;
}

/* One search token: a terminal or an arithmetic op, with the stack
 * shape it needs and produces. */
typedef struct {
    CodegenOp op;
    int arg;
    int required;   /* minimum stack depth before the token */
    int delta;      /* net stack-depth change */
} CodegenSearchToken;

static int search_shape_valid(const CodegenSearchToken* tokens,
                              const int* indices, int len) {
    int depth = 0;
    for (int i = 0; i < len; i++) {
        const CodegenSearchToken* t = &tokens[indices[i]];
        if (depth < t->required) return 0;
        depth += t->delta;
        if (depth < 0 || depth > CODEGEN_STACK_MAX) return 0;
    }
    return depth == 1;
}

/* Evaluate one stack-valid candidate on one example. Returns 1 and
 * sets *result_out on success; 0 on division by zero or a non-finite
 * intermediate (a failed candidate, not a failed search). */
static int search_eval(const CodegenSearchToken* tokens, const int* indices,
                       int len, const CodegenSearchConfig* config,
                       const CodegenExample* example, float* result_out) {
    float stack[CODEGEN_STACK_MAX];
    int sp = 0;
    for (int i = 0; i < len; i++) {
        const CodegenSearchToken* t = &tokens[indices[i]];
        float a, b;
        switch (t->op) {
            case CG_OP_LOAD_INPUT:
                stack[sp++] = example->inputs.values[t->arg];
                break;
            case CG_OP_PUSH_CONST:
                stack[sp++] = config->constants[t->arg];
                break;
            case CG_OP_NEG:
                stack[sp - 1] = -stack[sp - 1];
                break;
            default:   /* binary arithmetic ops */
                b = stack[--sp];
                a = stack[--sp];
                if (t->op == CG_OP_ADD) a = a + b;
                else if (t->op == CG_OP_SUB) a = a - b;
                else if (t->op == CG_OP_MUL) a = a * b;
                else if (t->op == CG_OP_DIV) {
                    if (b == 0.0f) return 0;
                    a = a / b;
                } else {   /* CG_OP_CMP_LT */
                    a = (a < b) ? 1.0f : 0.0f;
                }
                if (!isfinite(a)) return 0;
                stack[sp++] = a;
                break;
        }
    }
    if (sp != 1) return 0;
    *result_out = stack[0];
    return 1;
}

agi_status codegen_search_arithmetic(const char* experiment_id,
                                     const CodegenExample* examples,
                                     int example_count,
                                     const CodegenSearchConfig* config,
                                     CodegenProgram* out,
                                     CodegenSearchStats* stats) {
    if (!experiment_id || experiment_id[0] == '\0' ||
        strlen(experiment_id) >= CODEGEN_EXPERIMENT_ID_MAX ||
        !examples || example_count < 1 ||
        example_count > CODEGEN_SEARCH_MAX_EXAMPLES ||
        !config || !out ||
        config->input_count < 1 ||
        config->input_count > CODEGEN_MAX_INPUTS ||
        config->const_count < 0 ||
        config->const_count > CODEGEN_MAX_CONSTANTS ||
        (config->const_count > 0 && !config->constants) ||
        config->max_body_len < 1 ||
        config->max_body_len > CODEGEN_SEARCH_MAX_BODY ||
        config->max_candidates < 1 ||
        config->max_candidates > CODEGEN_SEARCH_MAX_CANDIDATES ||
        !isfinite(config->tolerance) || config->tolerance < 0.0f ||
        config->op_mask == 0 ||
        (config->op_mask & ~(uint32_t)CODEGEN_SEARCH_ALL_OPS) != 0) {
        return AGI_REPORT(AGI_ERR_INVALID,
                          "codegen_search_arithmetic: bad argument");
    }
    for (int i = 0; i < config->const_count; i++) {
        if (!isfinite(config->constants[i])) {
            return AGI_REPORT(AGI_ERR_INVALID,
                              "codegen_search_arithmetic: non-finite constant");
        }
    }
    for (int i = 0; i < example_count; i++) {
        if (examples[i].inputs.count != config->input_count ||
            !isfinite(examples[i].expected)) {
            return AGI_REPORT(AGI_ERR_INVALID,
                              "codegen_search_arithmetic: bad example");
        }
        for (int j = 0; j < config->input_count; j++) {
            if (!isfinite(examples[i].inputs.values[j])) {
                return AGI_REPORT(AGI_ERR_INVALID,
                                  "codegen_search_arithmetic: non-finite input");
            }
        }
    }

    /* Token order is the enumeration order: inputs, constants, ops. */
    CodegenSearchToken tokens[CODEGEN_MAX_INPUTS + CODEGEN_MAX_CONSTANTS + 6];
    int token_count = 0;
    for (int i = 0; i < config->input_count; i++) {
        tokens[token_count++] = (CodegenSearchToken){CG_OP_LOAD_INPUT, i, 0, 1};
    }
    for (int i = 0; i < config->const_count; i++) {
        tokens[token_count++] = (CodegenSearchToken){CG_OP_PUSH_CONST, i, 0, 1};
    }
    static const struct {
        uint32_t mask;
        CodegenOp op;
        int required;
        int delta;
    } search_ops[] = {
        {CODEGEN_SEARCH_ADD,    CG_OP_ADD,    2, -1},
        {CODEGEN_SEARCH_SUB,    CG_OP_SUB,    2, -1},
        {CODEGEN_SEARCH_MUL,    CG_OP_MUL,    2, -1},
        {CODEGEN_SEARCH_DIV,    CG_OP_DIV,    2, -1},
        {CODEGEN_SEARCH_NEG,    CG_OP_NEG,    1,  0},
        {CODEGEN_SEARCH_CMP_LT, CG_OP_CMP_LT, 2, -1},
    };
    for (size_t i = 0; i < sizeof(search_ops) / sizeof(search_ops[0]); i++) {
        if (config->op_mask & search_ops[i].mask) {
            tokens[token_count++] = (CodegenSearchToken){
                search_ops[i].op, 0, search_ops[i].required,
                search_ops[i].delta};
        }
    }

    CodegenSearchStats local = {0};
    int indices[CODEGEN_SEARCH_MAX_BODY];
    for (int len = 1; len <= config->max_body_len; len++) {
        for (int i = 0; i < len; i++) indices[i] = 0;
        for (;;) {
            if (local.candidates_examined >= config->max_candidates) {
                local.budget_exhausted = 1;
                if (stats) *stats = local;
                return AGI_ERR_NOT_FOUND;
            }
            local.candidates_examined++;
            if (search_shape_valid(tokens, indices, len)) {
                local.candidates_evaluated++;
                int fits = 1;
                for (int e = 0; e < example_count; e++) {
                    float result;
                    local.examples_evaluated++;
                    if (!search_eval(tokens, indices, len, config,
                                     &examples[e], &result) ||
                        fabsf(result - examples[e].expected) >
                            config->tolerance) {
                        fits = 0;
                        break;
                    }
                }
                if (fits) {
                    CodegenProgram tmp;
                    codegen_program_init(&tmp, experiment_id);
                    for (int i = 0; i < len; i++) {
                        const CodegenSearchToken* t = &tokens[indices[i]];
                        agi_status st;
                        if (t->op == CG_OP_PUSH_CONST) {
                            int const_index = -1;
                            st = codegen_program_add_constant(
                                &tmp, config->constants[t->arg], &const_index);
                            if (st == AGI_OK) {
                                st = codegen_program_append(
                                    &tmp, CG_OP_PUSH_CONST, const_index);
                            }
                        } else {
                            st = codegen_program_append(&tmp, t->op, t->arg);
                        }
                        if (st != AGI_OK) return AGI_ERR_STATE;
                    }
                    if (codegen_program_append(&tmp, CG_OP_EMIT, 0) != AGI_OK ||
                        codegen_program_append(&tmp, CG_OP_HALT, 0) != AGI_OK) {
                        return AGI_ERR_STATE;
                    }
                    local.found_body_len = len;
                    *out = tmp;
                    if (stats) *stats = local;
                    return AGI_OK;
                }
            }
            /* Odometer increment, rightmost token fastest. */
            int pos = len - 1;
            while (pos >= 0) {
                indices[pos]++;
                if (indices[pos] < token_count) break;
                indices[pos] = 0;
                pos--;
            }
            if (pos < 0) break;
        }
    }
    if (stats) *stats = local;
    return AGI_ERR_NOT_FOUND;
}

int code_generation_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return code_generation_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CodeGenerationReportMsg)) {
        return -1;
    }
    CodeGenerationReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.programs_validated !=
            (int64_t)state.programs_validated ||
        payload.programs_rejected !=
            (int64_t)state.programs_rejected ||
        payload.programs_interpreted !=
            (int64_t)state.programs_interpreted ||
        payload.steps_executed != (int64_t)state.steps_executed ||
        payload.budget_exhaustions !=
            (int64_t)state.budget_exhaustions ||
        payload.run_count != (int64_t)state.run_count) {
        return -1;
    }
    return 0;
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
