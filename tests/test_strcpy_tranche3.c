/* Bounded-copy migration tranche 3: variable, contract,
 * programming, and macro records land intact through
 * safe_strcpy; oversize input still rejects whole (never
 * truncated into a collision) with state untouched. */
#include "contract.h"
#include "macro.h"
#include "programming.h"
#include "variable.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

int main(void) {
    /* variable: define/set exact, oversize is a no-op. */
    VariableState vs;
    variable_init(&vs);
    variable_define(&vs, "threshold", "double", "cognition", 1);
    variable_set_value(&vs, "0.75");
    const VariableDescriptor* vd = variable_descriptor(&vs);
    assert(vd && strcmp(vd->name, "threshold") == 0);
    assert(strcmp(vd->type, "double") == 0);
    assert(strcmp(vd->scope, "cognition") == 0);
    assert(strcmp(vd->value, "0.75") == 0 && vd->initialized == 1);
    char long_name[VARIABLE_NAME_MAX + 8];
    memset(long_name, 'x', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    variable_define(&vs, long_name, "double", "cognition", 1);
    assert(strcmp(variable_descriptor(&vs)->name, "threshold") == 0);

    VariableReportMsg vmsg;
    memset(&vmsg, 0, sizeof(vmsg));
    memcpy(vmsg.name, "gain", sizeof("gain"));
    memcpy(vmsg.type, "float", sizeof("float"));
    memcpy(vmsg.value, "1.5", sizeof("1.5"));
    memcpy(vmsg.scope, "sensors", sizeof("sensors"));
    vmsg.mutable_flag = 0;
    vmsg.initialized = 1;
    Message msg = notify(&vmsg, sizeof(vmsg));
    variable_init(variable_module_state());
    assert(variable_handle_message(&msg) == 0);
    vd = variable_descriptor(variable_module_state());
    assert(vd && strcmp(vd->name, "gain") == 0);
    assert(strcmp(vd->value, "1.5") == 0);

    /* contract: define exact, oversize text is a no-op. */
    ContractState cs;
    contract_init(&cs);
    contract_define(&cs, "teach", "fact", "proposed", "reject");
    const ContractDescriptor* cd = contract_descriptor(&cs);
    assert(cd && strcmp(cd->name, "teach") == 0);
    assert(strcmp(cd->input, "fact") == 0);
    assert(strcmp(cd->output, "proposed") == 0);
    assert(strcmp(cd->failure_mode, "reject") == 0);
    char long_text[CONTRACT_TEXT_MAX + 8];
    memset(long_text, 'y', sizeof(long_text) - 1);
    long_text[sizeof(long_text) - 1] = '\0';
    contract_define(&cs, "other", long_text, "proposed", "reject");
    assert(strcmp(contract_descriptor(&cs)->name, "teach") == 0);

    ContractReportMsg cmsg;
    memset(&cmsg, 0, sizeof(cmsg));
    memcpy(cmsg.name, "query", sizeof("query"));
    memcpy(cmsg.input, "question", sizeof("question"));
    memcpy(cmsg.output, "answer", sizeof("answer"));
    memcpy(cmsg.failure_mode, "abstain", sizeof("abstain"));
    cmsg.enforced = 1;
    msg = notify(&cmsg, sizeof(cmsg));
    contract_init(contract_module_state());
    assert(contract_handle_message(&msg) == 0);
    cd = contract_descriptor(contract_module_state());
    assert(cd && strcmp(cd->name, "query") == 0);
    assert(strcmp(cd->failure_mode, "abstain") == 0);
    assert(cd->enforced == 1);

    /* programming: program/line/variable/function exact. */
    ProgrammingState ps;
    programming_init(&ps);
    assert(programming_create_program(&ps, "demo", LANG_C) == 0);
    assert(strcmp(ps.programs[0].name, "demo") == 0);
    assert(programming_add_code_line(&ps, "return 0;") == 0);
    assert(strcmp(ps.programs[0].code[0], "return 0;") == 0);
    char long_line[80];
    memset(long_line, 'z', sizeof(long_line) - 1);
    long_line[sizeof(long_line) - 1] = '\0';
    assert(programming_add_code_line(&ps, long_line) == -1);
    assert(ps.programs[0].code_lines == 1);
    assert(programming_set_variable(&ps, "gain", "float", 1.5f) == 0);
    assert(programming_set_variable(&ps, "gain", "double", 2.5f) == 0);
    assert(ps.variable_count == 1);
    assert(strcmp(ps.variables[0].name, "gain") == 0);
    assert(strcmp(ps.variables[0].type, "double") == 0);
    assert(programming_get_variable(&ps, "gain") == 2.5f);
    const char* params[] = {"alpha", "beta"};
    assert(programming_define_function(&ps, "add", params, 2) == 0);
    assert(strcmp(ps.functions[0].name, "add") == 0);
    assert(strcmp(ps.functions[0].params[0], "alpha") == 0);
    assert(strcmp(ps.functions[0].params[1], "beta") == 0);

    /* macro: define/expand exact; too-small out untouched. */
    MacroState ms;
    macro_init(&ms);
    macro_define(&ms, "SQUARE", "x", "((x) * (x))");
    assert(strcmp(ms.name, "SQUARE") == 0);
    assert(strcmp(ms.params, "x") == 0);
    assert(strcmp(ms.body, "((x) * (x))") == 0);
    char out[32];
    memset(out, '#', sizeof(out));
    macro_expand(&ms, NULL, out, 4);
    assert(out[0] == '#' && ms.expansion_count == 0);
    macro_expand(&ms, NULL, out, (int)sizeof(out));
    assert(strcmp(out, "((x) * (x))") == 0);
    assert(ms.expansion_count == 1);

    MacroReportMsg mmsg;
    memset(&mmsg, 0, sizeof(mmsg));
    memcpy(mmsg.name, "MAX", sizeof("MAX"));
    memcpy(mmsg.params, "a,b", sizeof("a,b"));
    memcpy(mmsg.body, "((a) > (b))", sizeof("((a) > (b))"));
    mmsg.expansion_count = 3;
    mmsg.is_defined = 1;
    msg = notify(&mmsg, sizeof(mmsg));
    macro_init(macro_module_state());
    assert(macro_handle_message(&msg) == 0);
    assert(strcmp(macro_module_state()->name, "MAX") == 0);
    assert(strcmp(macro_module_state()->params, "a,b") == 0);
    assert(strcmp(macro_module_state()->body, "((a) > (b))") == 0);
    assert(macro_module_state()->expansion_count == 3);

    printf("test_strcpy_tranche3: OK\n");
    return 0;
}
