/* Dummy-handler tranche 20: function-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates callability, requirement,
 * nullability, or a count, and nothing is called. */
#include "function.h"
#include "functions.h"
#include "parameter.h"
#include "parameters.h"
#include "return_value.h"
#include "return_values.h"
#include "port.h"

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

static FunctionReportMsg good_function(void) {
    FunctionReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "cognition_think");
    strcpy(m.signature, "int cognition_think(const char* input)");
    strcpy(m.module_name, "cognition");
    m.parameter_count = 1;
    m.risk_level = 2;
    m.callable = 1;
    return m;
}

static ParameterReportMsg good_parameter(void) {
    ParameterReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "input");
    strcpy(m.type_name, "const char*");
    m.position = 0;
    m.required = 1;
    return m;
}

static ReturnValueReportMsg good_return(void) {
    ReturnValueReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.type_name, "int");
    strcpy(m.meaning, "0 on success, -1 on rejection");
    m.nullable = 0;
    m.error_code = -1;
    return m;
}

static void test_function(void) {
    function_init(function_module_state());
    FunctionState* fs = function_module_state();
    assert(!fs->initialized && function_descriptor(fs) == NULL);

    FunctionReportMsg good = good_function();
    Message msg = notify(&good, sizeof(good));
    assert(function_handle_message(&msg) == 0);
    const FunctionDescriptor* d = function_descriptor(fs);
    assert(d && strcmp(d->name, "cognition_think") == 0);
    assert(strcmp(d->signature,
                  "int cognition_think(const char* input)") == 0);
    assert(strcmp(d->module_name, "cognition") == 0);
    assert(d->parameter_count == 1 && d->risk_level == 2);
    assert(d->callable == 1);

    /* Malformed payloads reject with state untouched. */
    FunctionReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(function_handle_message(&msg) == -1);
    msg = notify(&bad, sizeof(bad));
    msg.type = MSG_REQUEST;
    assert(function_handle_message(&msg) == -1);
    assert(function_handle_message(NULL) == -1);
    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(function_handle_message(&msg) == -1);
    bad = good;
    bad.name[20] = 'x'; /* nonzero past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(function_handle_message(&msg) == -1);
    bad = good;
    memset(bad.signature, 'a', sizeof(bad.signature));
    msg = notify(&bad, sizeof(bad));
    assert(function_handle_message(&msg) == -1);
    bad = good;
    memset(bad.module_name, 0, sizeof(bad.module_name));
    msg = notify(&bad, sizeof(bad));
    assert(function_handle_message(&msg) == -1);
    bad = good;
    bad.parameter_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(function_handle_message(&msg) == -1);
    bad = good;
    bad.risk_level = -1;
    msg = notify(&bad, sizeof(bad));
    assert(function_handle_message(&msg) == -1);
    bad = good;
    bad.callable = 2;
    msg = notify(&bad, sizeof(bad));
    assert(function_handle_message(&msg) == -1);
    d = function_descriptor(fs);
    assert(d && strcmp(d->name, "cognition_think") == 0);
    assert(d->risk_level == 2 && d->callable == 1);

    /* Explicit define resets risk/callable instead of
     * carrying them over stale or inventing callability. */
    function_define(fs, "memory_recall", "int memory_recall(void)",
                    "memory", 0);
    d = function_descriptor(fs);
    assert(d && strcmp(d->name, "memory_recall") == 0);
    assert(d->risk_level == 0 && d->callable == 0);
    function_set_risk(fs, 3);
    function_set_risk(fs, -1);
    function_set_callable(fs, 1);
    function_set_callable(fs, 7);
    d = function_descriptor(fs);
    assert(d && d->risk_level == 3 && d->callable == 1);

    /* Over-long and empty text reject instead of
     * truncating into a collision. */
    char long_name[FUNCTION_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    function_define(fs, long_name, "int f(void)", "m", 0);
    function_define(fs, "", "int f(void)", "m", 0);
    function_define(fs, "f", "int f(void)", "m", -1);
    function_define(NULL, "f", "int f(void)", "m", 0);
    d = function_descriptor(fs);
    assert(d && strcmp(d->name, "memory_recall") == 0);

    /* Setters on an undefined function are a no-op. */
    FunctionState fresh;
    function_init(&fresh);
    function_set_risk(&fresh, 1);
    function_set_callable(&fresh, 1);
    assert(!fresh.initialized && function_descriptor(&fresh) == NULL);
    function_init(NULL);
    function_run(NULL);
    function_cleanup(NULL);
    assert(function_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) function_run(fs);
    d = function_descriptor(fs);
    assert(d && d->risk_level == 3 && d->callable == 1);
}

static void test_functions(void) {
    functions_init(functions_module_state());
    FunctionsState* fs = functions_module_state();
    assert(functions_count(fs) == 0 && fs->callable_count == 0);

    FunctionReportMsg good = good_function();
    Message msg = notify(&good, sizeof(good));
    assert(functions_handle_message(&msg) == 0);
    assert(functions_count(fs) == 1 && fs->callable_count == 1);
    const FunctionDescriptor* d = functions_find(fs, "cognition_think");
    assert(d && d->callable == 1);

    /* Duplicate name rejects instead of silently
     * replacing; malformed payloads leave state untouched. */
    assert(functions_handle_message(&msg) == -1);
    FunctionReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "other");
    bad.callable = -1;
    msg = notify(&bad, sizeof(bad));
    assert(functions_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(functions_handle_message(&msg) == -1);
    assert(functions_count(fs) == 1 && fs->callable_count == 1);

    /* Derived count is exact on append and on explicit
     * set_callable, not only after a tick. */
    FunctionDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "memory_recall");
    strcpy(desc.signature, "int memory_recall(void)");
    strcpy(desc.module_name, "memory");
    assert(functions_add(fs, &desc) == 1);
    assert(fs->callable_count == 1);
    assert(functions_set_callable(fs, "memory_recall", 1) == 0);
    assert(fs->callable_count == 2);
    assert(functions_set_callable(fs, "memory_recall", 2) == -1);
    assert(functions_set_callable(fs, "nope", 1) == -1);
    assert(fs->callable_count == 2);
    assert(functions_add(fs, &desc) == -1);
    desc.parameter_count = -1;
    memset(desc.name, 0, sizeof(desc.name));
    strcpy(desc.name, "new_fn");
    assert(functions_add(fs, &desc) == -1);
    assert(functions_add(NULL, &desc) == -1);
    assert(functions_add(fs, NULL) == -1);
    assert(functions_find(fs, "nope") == NULL);
    assert(functions_count(NULL) == 0);

    FunctionsState full;
    functions_init(&full);
    for (int i = 0; i < FUNCTIONS_MAX; i++) {
        memset(&desc, 0, sizeof(desc));
        snprintf(desc.name, sizeof(desc.name), "fn%d", i);
        strcpy(desc.signature, "int f(void)");
        strcpy(desc.module_name, "m");
        assert(functions_add(&full, &desc) == i);
    }
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "one_more");
    strcpy(desc.signature, "int f(void)");
    strcpy(desc.module_name, "m");
    assert(functions_add(&full, &desc) == -1);

    for (int i = 0; i < 200; i++) functions_run(fs);
    assert(functions_count(fs) == 2 && fs->callable_count == 2);
}

static void test_parameter(void) {
    parameter_init(parameter_module_state());
    ParameterState* ps = parameter_module_state();
    assert(!ps->initialized && parameter_descriptor(ps) == NULL);

    ParameterReportMsg good = good_parameter();
    Message msg = notify(&good, sizeof(good));
    assert(parameter_handle_message(&msg) == 0);
    const ParameterDescriptor* d = parameter_descriptor(ps);
    assert(d && strcmp(d->name, "input") == 0);
    assert(strcmp(d->type_name, "const char*") == 0);
    assert(d->position == 0 && d->required == 1);

    ParameterReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(parameter_handle_message(&msg) == -1);
    msg = notify(&bad, sizeof(bad));
    msg.type = MSG_REQUEST;
    assert(parameter_handle_message(&msg) == -1);
    assert(parameter_handle_message(NULL) == -1);
    bad = good;
    memset(bad.type_name, 0, sizeof(bad.type_name));
    msg = notify(&bad, sizeof(bad));
    assert(parameter_handle_message(&msg) == -1);
    bad = good;
    bad.name[10] = 'x'; /* nonzero past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(parameter_handle_message(&msg) == -1);
    bad = good;
    memset(bad.name, 'a', sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(parameter_handle_message(&msg) == -1);
    bad = good;
    bad.position = -1;
    msg = notify(&bad, sizeof(bad));
    assert(parameter_handle_message(&msg) == -1);
    bad = good;
    bad.required = 2;
    msg = notify(&bad, sizeof(bad));
    assert(parameter_handle_message(&msg) == -1);
    d = parameter_descriptor(ps);
    assert(d && strcmp(d->name, "input") == 0 && d->required == 1);

    /* Explicit define resets required instead of carrying
     * it over stale or inventing a requirement. */
    parameter_define(ps, "count", "int", 1);
    d = parameter_descriptor(ps);
    assert(d && strcmp(d->name, "count") == 0);
    assert(d->position == 1 && d->required == 0);
    parameter_set_required(ps, 1);
    parameter_set_required(ps, 7);
    d = parameter_descriptor(ps);
    assert(d && d->required == 1);

    char long_name[PARAMETER_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    parameter_define(ps, long_name, "int", 0);
    parameter_define(ps, "", "int", 0);
    parameter_define(ps, "x", "int", -1);
    parameter_define(NULL, "x", "int", 0);
    d = parameter_descriptor(ps);
    assert(d && strcmp(d->name, "count") == 0);

    ParameterState fresh;
    parameter_init(&fresh);
    parameter_set_required(&fresh, 1);
    assert(!fresh.initialized && parameter_descriptor(&fresh) == NULL);
    parameter_init(NULL);
    parameter_run(NULL);
    parameter_cleanup(NULL);
    assert(parameter_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) parameter_run(ps);
    d = parameter_descriptor(ps);
    assert(d && d->position == 1 && d->required == 1);
}

static void test_parameters(void) {
    parameters_init(parameters_module_state());
    ParametersState* ps = parameters_module_state();
    assert(parameters_count(ps) == 0 && ps->required_count == 0);

    ParameterReportMsg good = good_parameter();
    Message msg = notify(&good, sizeof(good));
    assert(parameters_handle_message(&msg) == 0);
    assert(parameters_count(ps) == 1 && ps->required_count == 1);

    /* Duplicate name or position rejects; malformed
     * payloads leave state untouched. */
    assert(parameters_handle_message(&msg) == -1);
    ParameterReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "other"); /* same position 0 */
    msg = notify(&bad, sizeof(bad));
    assert(parameters_handle_message(&msg) == -1);
    bad.position = 1;
    bad.required = -1;
    msg = notify(&bad, sizeof(bad));
    assert(parameters_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(parameters_handle_message(&msg) == -1);
    assert(parameters_count(ps) == 1 && ps->required_count == 1);

    ParameterDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "count");
    strcpy(desc.type_name, "int");
    desc.position = 1;
    assert(parameters_add(ps, &desc) == 1);
    assert(ps->required_count == 1);
    assert(parameters_add(ps, &desc) == -1);
    desc.position = -1;
    memset(desc.name, 0, sizeof(desc.name));
    strcpy(desc.name, "new_param");
    assert(parameters_add(ps, &desc) == -1);
    assert(parameters_add(NULL, &desc) == -1);
    assert(parameters_add(ps, NULL) == -1);
    assert(parameters_find(ps, "nope") == NULL);
    assert(parameters_count(NULL) == 0);

    ParametersState full;
    parameters_init(&full);
    for (int i = 0; i < PARAMETERS_MAX; i++) {
        memset(&desc, 0, sizeof(desc));
        snprintf(desc.name, sizeof(desc.name), "p%d", i);
        strcpy(desc.type_name, "int");
        desc.position = i;
        assert(parameters_add(&full, &desc) == i);
    }
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "one_more");
    strcpy(desc.type_name, "int");
    desc.position = PARAMETERS_MAX;
    assert(parameters_add(&full, &desc) == -1);

    for (int i = 0; i < 200; i++) parameters_run(ps);
    assert(parameters_count(ps) == 2 && ps->required_count == 1);
}

static void test_return_value(void) {
    return_value_init(return_value_module_state());
    ReturnValueState* rs = return_value_module_state();
    assert(!rs->initialized && return_value_descriptor(rs) == NULL);

    ReturnValueReportMsg good = good_return();
    Message msg = notify(&good, sizeof(good));
    assert(return_value_handle_message(&msg) == 0);
    const ReturnValueDescriptor* d = return_value_descriptor(rs);
    assert(d && strcmp(d->type_name, "int") == 0);
    assert(strcmp(d->meaning, "0 on success, -1 on rejection") == 0);
    assert(d->nullable == 0 && d->error_code == -1);

    /* Empty meaning is unreported, recorded exactly. */
    ReturnValueReportMsg bare = good;
    memset(bare.type_name, 0, sizeof(bare.type_name));
    strcpy(bare.type_name, "void*");
    memset(bare.meaning, 0, sizeof(bare.meaning));
    bare.nullable = 1;
    bare.error_code = 0;
    msg = notify(&bare, sizeof(bare));
    assert(return_value_handle_message(&msg) == 0);
    d = return_value_descriptor(rs);
    assert(d && d->meaning[0] == '\0' && d->nullable == 1);

    ReturnValueReportMsg bad = bare;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(return_value_handle_message(&msg) == -1);
    msg = notify(&bad, sizeof(bad));
    msg.type = MSG_REQUEST;
    assert(return_value_handle_message(&msg) == -1);
    assert(return_value_handle_message(NULL) == -1);
    bad = bare;
    memset(bad.type_name, 0, sizeof(bad.type_name));
    msg = notify(&bad, sizeof(bad));
    assert(return_value_handle_message(&msg) == -1);
    bad = bare;
    bad.type_name[10] = 'x'; /* nonzero past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(return_value_handle_message(&msg) == -1);
    bad = bare;
    memset(bad.meaning, 'a', sizeof(bad.meaning));
    msg = notify(&bad, sizeof(bad));
    assert(return_value_handle_message(&msg) == -1);
    bad = bare;
    bad.nullable = 2;
    msg = notify(&bad, sizeof(bad));
    assert(return_value_handle_message(&msg) == -1);
    d = return_value_descriptor(rs);
    assert(d && strcmp(d->type_name, "void*") == 0);
    assert(d->nullable == 1 && d->error_code == 0);

    /* Explicit define resets nullable/error_code instead
     * of carrying them over stale. */
    return_value_define(rs, "size_t", "bytes written");
    d = return_value_descriptor(rs);
    assert(d && strcmp(d->type_name, "size_t") == 0);
    assert(d->nullable == 0 && d->error_code == 0);
    return_value_set_nullable(rs, 1);
    return_value_set_nullable(rs, 7);
    return_value_set_error_code(rs, -2);
    d = return_value_descriptor(rs);
    assert(d && d->nullable == 1 && d->error_code == -2);

    char long_type[RETURN_VALUE_TYPE_MAX + 8];
    memset(long_type, 'a', sizeof(long_type) - 1);
    long_type[sizeof(long_type) - 1] = '\0';
    return_value_define(rs, long_type, "x");
    return_value_define(rs, "", "x");
    return_value_define(NULL, "int", "x");
    d = return_value_descriptor(rs);
    assert(d && strcmp(d->type_name, "size_t") == 0);

    ReturnValueState fresh;
    return_value_init(&fresh);
    return_value_set_nullable(&fresh, 1);
    return_value_set_error_code(&fresh, -1);
    assert(!fresh.initialized && return_value_descriptor(&fresh) == NULL);
    return_value_init(NULL);
    return_value_run(NULL);
    return_value_cleanup(NULL);
    assert(return_value_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) return_value_run(rs);
    d = return_value_descriptor(rs);
    assert(d && d->nullable == 1 && d->error_code == -2);
}

static void test_return_values(void) {
    return_values_init(return_values_module_state());
    ReturnValuesState* rs = return_values_module_state();
    assert(return_values_count(rs) == 0 && rs->nullable_count == 0);

    ReturnValueReportMsg good = good_return();
    Message msg = notify(&good, sizeof(good));
    assert(return_values_handle_message(&msg) == 0);
    assert(return_values_count(rs) == 1 && rs->nullable_count == 0);
    const ReturnValueDescriptor* d = return_values_get(rs, 0);
    assert(d && strcmp(d->type_name, "int") == 0);
    assert(return_values_get(rs, 1) == NULL);
    assert(return_values_get(rs, -1) == NULL);

    /* Exact duplicate rejects; malformed payloads leave
     * state untouched. */
    assert(return_values_handle_message(&msg) == -1);
    ReturnValueReportMsg bad = good;
    bad.nullable = 2;
    msg = notify(&bad, sizeof(bad));
    assert(return_values_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(return_values_handle_message(&msg) == -1);
    assert(return_values_count(rs) == 1 && rs->nullable_count == 0);

    ReturnValueDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.type_name, "void*");
    desc.nullable = 1;
    assert(return_values_add(rs, &desc) == 1);
    assert(rs->nullable_count == 1);
    assert(return_values_add(rs, &desc) == -1);
    desc.nullable = 2;
    desc.error_code = 1;
    assert(return_values_add(rs, &desc) == -1);
    assert(return_values_add(NULL, &desc) == -1);
    assert(return_values_add(rs, NULL) == -1);
    assert(return_values_count(NULL) == 0);
    assert(return_values_get(NULL, 0) == NULL);

    ReturnValuesState full;
    return_values_init(&full);
    for (int i = 0; i < RETURN_VALUES_MAX; i++) {
        memset(&desc, 0, sizeof(desc));
        strcpy(desc.type_name, "int");
        desc.error_code = i;
        assert(return_values_add(&full, &desc) == i);
    }
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.type_name, "int");
    desc.error_code = RETURN_VALUES_MAX;
    assert(return_values_add(&full, &desc) == -1);

    for (int i = 0; i < 200; i++) return_values_run(rs);
    assert(return_values_count(rs) == 2 && rs->nullable_count == 1);
}

int main(void) {
    test_function();
    test_functions();
    test_parameter();
    test_parameters();
    test_return_value();
    test_return_values();
    printf("function handler tests passed\n");
    return 0;
}
