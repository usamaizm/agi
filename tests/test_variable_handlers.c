/* Dummy-handler tranche 21: variable-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates initialization, activity, packing,
 * an id, or a count, and nothing is assigned or
 * activated. */
#include "variable.h"
#include "variables.h"
#include "object.h"
#include "objects.h"
#include "struct.h"
#include "structs.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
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

static VariableReportMsg good_variable(void) {
    VariableReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "threshold");
    strcpy(m.type, "double");
    strcpy(m.value, "0.75");
    strcpy(m.scope, "cognition");
    m.mutable_flag = 1;
    m.initialized = 1;
    return m;
}

static ObjectReportMsg good_object(void) {
    ObjectReportMsg m;
    memset(&m, 0, sizeof(m));
    m.id = 7;
    strcpy(m.name, "sensor_rig");
    strcpy(m.type, "rig");
    strcpy(m.owner_module, "sensors");
    m.active = 1;
    return m;
}

static StructReportMsg good_struct(void) {
    StructReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "Message");
    m.size_bytes = 272;
    m.field_count = 5;
    m.packed = 0;
    return m;
}

static void test_variable(void) {
    variable_init(variable_module_state());
    VariableState* vs = variable_module_state();
    assert(variable_descriptor(vs) == NULL);

    VariableReportMsg good = good_variable();
    Message msg = notify(&good, sizeof(good));
    assert(variable_handle_message(&msg) == 0);
    const VariableDescriptor* d = variable_descriptor(vs);
    assert(d && strcmp(d->name, "threshold") == 0);
    assert(strcmp(d->type, "double") == 0);
    assert(strcmp(d->value, "0.75") == 0);
    assert(strcmp(d->scope, "cognition") == 0);
    assert(d->mutable_flag == 1 && d->initialized == 1);

    /* Malformed payloads reject with state untouched. */
    VariableReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(variable_handle_message(&msg) == -1);
    msg = notify(&bad, sizeof(bad));
    msg.type = MSG_REQUEST;
    assert(variable_handle_message(&msg) == -1);
    assert(variable_handle_message(NULL) == -1);
    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(variable_handle_message(&msg) == -1);
    bad = good;
    bad.name[20] = 'x'; /* nonzero past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(variable_handle_message(&msg) == -1);
    bad = good;
    memset(bad.type, 'a', sizeof(bad.type));
    msg = notify(&bad, sizeof(bad));
    assert(variable_handle_message(&msg) == -1);
    bad = good;
    memset(bad.scope, 0, sizeof(bad.scope));
    msg = notify(&bad, sizeof(bad));
    assert(variable_handle_message(&msg) == -1);
    bad = good;
    bad.mutable_flag = 2;
    msg = notify(&bad, sizeof(bad));
    assert(variable_handle_message(&msg) == -1);
    bad = good;
    bad.initialized = -1;
    msg = notify(&bad, sizeof(bad));
    assert(variable_handle_message(&msg) == -1);
    /* Uninitialized yet carrying a value is inconsistent. */
    bad = good;
    bad.initialized = 0;
    msg = notify(&bad, sizeof(bad));
    assert(variable_handle_message(&msg) == -1);
    d = variable_descriptor(vs);
    assert(d && strcmp(d->value, "0.75") == 0 && d->initialized == 1);

    /* Explicit define resets value/initialized instead of
     * carrying them over stale or inventing initialization. */
    variable_define(vs, "limit", "int", "kernel", 0);
    d = variable_descriptor(vs);
    assert(d && strcmp(d->name, "limit") == 0);
    assert(d->value[0] == '\0' && d->initialized == 0);
    assert(d->mutable_flag == 0);
    variable_set_value(vs, "42");
    d = variable_descriptor(vs);
    assert(d && strcmp(d->value, "42") == 0 && d->initialized == 1);

    /* Over-long and empty text reject instead of
     * truncating into a collision; flags never coerce. */
    char long_name[VARIABLE_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    variable_define(vs, long_name, "int", "kernel", 0);
    variable_define(vs, "", "int", "kernel", 0);
    variable_define(vs, "x", "int", "kernel", 7);
    variable_define(NULL, "x", "int", "kernel", 0);
    char long_value[VARIABLE_VALUE_MAX + 8];
    memset(long_value, '9', sizeof(long_value) - 1);
    long_value[sizeof(long_value) - 1] = '\0';
    variable_set_value(vs, long_value);
    d = variable_descriptor(vs);
    assert(d && strcmp(d->name, "limit") == 0);
    assert(strcmp(d->value, "42") == 0);

    /* Setting a value on an undefined variable is a no-op. */
    VariableState fresh;
    variable_init(&fresh);
    variable_set_value(&fresh, "1");
    assert(variable_descriptor(&fresh) == NULL);
    variable_init(NULL);
    variable_run(NULL);
    variable_cleanup(NULL);
    assert(variable_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) variable_run(vs);
    d = variable_descriptor(vs);
    assert(d && strcmp(d->value, "42") == 0 && d->initialized == 1);
}

static void test_variables(void) {
    variables_init(variables_module_state());
    VariablesState* vs = variables_module_state();
    assert(variables_count(vs) == 0 && vs->mutable_count == 0);

    VariableReportMsg good = good_variable();
    Message msg = notify(&good, sizeof(good));
    assert(variables_handle_message(&msg) == 0);
    assert(variables_count(vs) == 1 && vs->mutable_count == 1);
    const VariableDescriptor* d = variables_find(vs, "threshold");
    assert(d && d->initialized == 1);

    /* Duplicate name rejects instead of silently
     * replacing; malformed payloads leave state untouched. */
    assert(variables_handle_message(&msg) == -1);
    VariableReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "other");
    bad.initialized = 0; /* still carries a value */
    msg = notify(&bad, sizeof(bad));
    assert(variables_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(variables_handle_message(&msg) == -1);
    assert(variables_count(vs) == 1 && vs->mutable_count == 1);

    /* Derived count is exact on append, not only after a
     * tick; explicit set_value marks initialized exactly. */
    VariableDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "limit");
    strcpy(desc.type, "int");
    strcpy(desc.scope, "kernel");
    assert(variables_add(vs, &desc) == 1);
    assert(vs->mutable_count == 1);
    d = variables_find(vs, "limit");
    assert(d && d->initialized == 0 && d->value[0] == '\0');
    assert(variables_set_value(vs, "limit", "42") == 0);
    d = variables_find(vs, "limit");
    assert(d && d->initialized == 1 && strcmp(d->value, "42") == 0);
    char long_value[VARIABLE_VALUE_MAX + 8];
    memset(long_value, '9', sizeof(long_value) - 1);
    long_value[sizeof(long_value) - 1] = '\0';
    assert(variables_set_value(vs, "limit", long_value) == -1);
    assert(variables_set_value(vs, "nope", "1") == -1);
    assert(variables_add(vs, &desc) == -1);
    desc.mutable_flag = 3;
    memset(desc.name, 0, sizeof(desc.name));
    strcpy(desc.name, "new_var");
    assert(variables_add(vs, &desc) == -1);
    assert(variables_count(vs) == 2 && vs->mutable_count == 1);

    /* Full table rejects. */
    VariablesState full;
    variables_init(&full);
    for (int i = 0; i < VARIABLES_MAX; i++) {
        VariableDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.name, sizeof(e.name), "v%d", i);
        strcpy(e.type, "int");
        strcpy(e.scope, "s");
        assert(variables_add(&full, &e) == i);
    }
    VariableDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.name, "overflow");
    strcpy(extra.type, "int");
    strcpy(extra.scope, "s");
    assert(variables_add(&full, &extra) == -1);
    assert(variables_count(&full) == VARIABLES_MAX);
    variables_init(NULL);
    variables_run(NULL);
    variables_cleanup(NULL);
    assert(variables_count(NULL) == 0);
    assert(variables_find(NULL, "x") == NULL);

    for (int i = 0; i < 200; i++) variables_run(vs);
    assert(variables_count(vs) == 2 && vs->mutable_count == 1);
}

static void test_object(void) {
    object_init(object_module_state());
    ObjectState* os = object_module_state();
    assert(!os->initialized && object_descriptor(os) == NULL);

    ObjectReportMsg good = good_object();
    Message msg = notify(&good, sizeof(good));
    assert(object_handle_message(&msg) == 0);
    const ObjectDescriptor* d = object_descriptor(os);
    assert(d && d->id == 7 && strcmp(d->name, "sensor_rig") == 0);
    assert(strcmp(d->type, "rig") == 0);
    assert(strcmp(d->owner_module, "sensors") == 0);
    assert(d->active == 1);

    ObjectReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(object_handle_message(&msg) == -1);
    msg = notify(&bad, sizeof(bad));
    msg.type = MSG_REQUEST;
    assert(object_handle_message(&msg) == -1);
    assert(object_handle_message(NULL) == -1);
    bad = good;
    bad.id = 0;
    msg = notify(&bad, sizeof(bad));
    assert(object_handle_message(&msg) == -1);
    bad = good;
    bad.id = -3;
    msg = notify(&bad, sizeof(bad));
    assert(object_handle_message(&msg) == -1);
    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(object_handle_message(&msg) == -1);
    bad = good;
    bad.type[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(object_handle_message(&msg) == -1);
    bad = good;
    memset(bad.owner_module, 'a', sizeof(bad.owner_module));
    msg = notify(&bad, sizeof(bad));
    assert(object_handle_message(&msg) == -1);
    bad = good;
    bad.active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(object_handle_message(&msg) == -1);
    d = object_descriptor(os);
    assert(d && d->id == 7 && d->active == 1);

    /* Explicit define invents no activity. */
    object_define(os, 9, "arm", "actuator", "motor");
    d = object_descriptor(os);
    assert(d && d->id == 9 && d->active == 0);
    object_set_active(os, 1);
    object_set_active(os, 7);
    d = object_descriptor(os);
    assert(d && d->active == 1);

    char long_name[OBJECT_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    object_define(os, 10, long_name, "actuator", "motor");
    object_define(os, 0, "x", "actuator", "motor");
    object_define(os, 10, "", "actuator", "motor");
    object_define(NULL, 10, "x", "actuator", "motor");
    d = object_descriptor(os);
    assert(d && d->id == 9 && strcmp(d->name, "arm") == 0);

    ObjectState fresh;
    object_init(&fresh);
    object_set_active(&fresh, 1);
    assert(!fresh.initialized && object_descriptor(&fresh) == NULL);
    object_init(NULL);
    object_run(NULL);
    object_cleanup(NULL);
    assert(object_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) object_run(os);
    d = object_descriptor(os);
    assert(d && d->active == 1);
}

static void test_objects(void) {
    objects_init(objects_module_state());
    ObjectsState* os = objects_module_state();
    assert(objects_count(os) == 0 && os->active_count == 0);
    assert(os->next_id == 1);

    ObjectReportMsg good = good_object();
    Message msg = notify(&good, sizeof(good));
    assert(objects_handle_message(&msg) == 0);
    assert(objects_count(os) == 1 && os->active_count == 1);
    /* next_id stays ahead of every recorded id. */
    assert(os->next_id == 8);
    const ObjectDescriptor* d = objects_find(os, "sensor_rig");
    assert(d && d->id == 7 && d->active == 1);

    /* Duplicate name and duplicate id reject instead of
     * silently replacing; no id is invented. */
    assert(objects_handle_message(&msg) == -1);
    ObjectReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "other_rig");
    msg = notify(&bad, sizeof(bad)); /* same id 7 */
    assert(objects_handle_message(&msg) == -1);
    bad.id = 0;
    msg = notify(&bad, sizeof(bad));
    assert(objects_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(objects_handle_message(&msg) == -1);
    assert(objects_count(os) == 1 && os->active_count == 1);
    assert(os->next_id == 8);

    ObjectDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    desc.id = 3;
    strcpy(desc.name, "arm");
    strcpy(desc.type, "actuator");
    strcpy(desc.owner_module, "motor");
    assert(objects_add(os, &desc) == 1);
    assert(os->active_count == 1 && os->next_id == 8);
    assert(objects_set_active(os, "arm", 1) == 0);
    assert(os->active_count == 2);
    assert(objects_set_active(os, "arm", 2) == -1);
    assert(objects_set_active(os, "nope", 1) == -1);
    assert(os->active_count == 2);
    assert(objects_add(os, &desc) == -1);
    desc.id = INT_MAX;
    memset(desc.name, 0, sizeof(desc.name));
    strcpy(desc.name, "huge");
    assert(objects_add(os, &desc) == -1);
    assert(objects_count(os) == 2);

    ObjectsState full;
    objects_init(&full);
    for (int i = 0; i < OBJECTS_MAX; i++) {
        ObjectDescriptor e;
        memset(&e, 0, sizeof(e));
        e.id = i + 1;
        snprintf(e.name, sizeof(e.name), "o%d", i);
        strcpy(e.type, "t");
        strcpy(e.owner_module, "m");
        assert(objects_add(&full, &e) == i);
    }
    ObjectDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    extra.id = OBJECTS_MAX + 1;
    strcpy(extra.name, "overflow");
    strcpy(extra.type, "t");
    strcpy(extra.owner_module, "m");
    assert(objects_add(&full, &extra) == -1);
    assert(objects_count(&full) == OBJECTS_MAX);
    objects_init(NULL);
    objects_run(NULL);
    objects_cleanup(NULL);
    assert(objects_count(NULL) == 0);
    assert(objects_find(NULL, "x") == NULL);

    for (int i = 0; i < 200; i++) objects_run(os);
    assert(objects_count(os) == 2 && os->active_count == 2);
}

static void test_struct(void) {
    struct_init(struct_module_state());
    StructState* ss = struct_module_state();
    assert(!ss->initialized && struct_descriptor(ss) == NULL);

    StructReportMsg good = good_struct();
    Message msg = notify(&good, sizeof(good));
    assert(struct_handle_message(&msg) == 0);
    const StructDescriptor* d = struct_descriptor(ss);
    assert(d && strcmp(d->name, "Message") == 0);
    assert(d->size_bytes == 272 && d->field_count == 5);
    assert(d->packed == 0);

    StructReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(struct_handle_message(&msg) == -1);
    msg = notify(&bad, sizeof(bad));
    msg.type = MSG_REQUEST;
    assert(struct_handle_message(&msg) == -1);
    assert(struct_handle_message(NULL) == -1);
    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(struct_handle_message(&msg) == -1);
    bad = good;
    bad.name[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(struct_handle_message(&msg) == -1);
    bad = good;
    memset(bad.name, 'a', sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(struct_handle_message(&msg) == -1);
    bad = good;
    bad.field_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(struct_handle_message(&msg) == -1);
    bad = good;
    bad.size_bytes = 0; /* fields with zero size */
    msg = notify(&bad, sizeof(bad));
    assert(struct_handle_message(&msg) == -1);
    bad = good;
    bad.packed = 2;
    msg = notify(&bad, sizeof(bad));
    assert(struct_handle_message(&msg) == -1);
    d = struct_descriptor(ss);
    assert(d && d->size_bytes == 272 && d->packed == 0);

    /* Explicit define resets packed instead of carrying
     * it over stale. */
    struct_set_packed(ss, 1);
    struct_define(ss, "Port", 64, 4);
    d = struct_descriptor(ss);
    assert(d && strcmp(d->name, "Port") == 0 && d->packed == 0);
    struct_set_packed(ss, 1);
    struct_set_packed(ss, 7);
    d = struct_descriptor(ss);
    assert(d && d->packed == 1);

    char long_name[STRUCT_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    struct_define(ss, long_name, 8, 1);
    struct_define(ss, "", 8, 1);
    struct_define(ss, "x", 8, -1);
    struct_define(ss, "x", 0, 1);
    struct_define(NULL, "x", 8, 1);
    d = struct_descriptor(ss);
    assert(d && strcmp(d->name, "Port") == 0);

    StructState fresh;
    struct_init(&fresh);
    struct_set_packed(&fresh, 1);
    assert(!fresh.initialized && struct_descriptor(&fresh) == NULL);
    struct_init(NULL);
    struct_run(NULL);
    struct_cleanup(NULL);
    assert(struct_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) struct_run(ss);
    d = struct_descriptor(ss);
    assert(d && d->packed == 1 && d->size_bytes == 64);
}

static void test_structs(void) {
    structs_init(structs_module_state());
    StructsState* ss = structs_module_state();
    assert(structs_count(ss) == 0 && ss->packed_count == 0);

    StructReportMsg good = good_struct();
    Message msg = notify(&good, sizeof(good));
    assert(structs_handle_message(&msg) == 0);
    assert(structs_count(ss) == 1 && ss->packed_count == 0);
    const StructDescriptor* d = structs_find(ss, "Message");
    assert(d && d->field_count == 5);

    assert(structs_handle_message(&msg) == -1);
    StructReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "Other");
    bad.packed = -1;
    msg = notify(&bad, sizeof(bad));
    assert(structs_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(structs_handle_message(&msg) == -1);
    assert(structs_count(ss) == 1 && ss->packed_count == 0);

    StructDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "Port");
    desc.size_bytes = 64;
    desc.field_count = 4;
    desc.packed = 1;
    assert(structs_add(ss, &desc) == 1);
    assert(ss->packed_count == 1);
    assert(structs_set_packed(ss, "Message", 1) == 0);
    assert(ss->packed_count == 2);
    assert(structs_set_packed(ss, "Message", 2) == -1);
    assert(structs_set_packed(ss, "nope", 1) == -1);
    assert(ss->packed_count == 2);
    assert(structs_add(ss, &desc) == -1);
    desc.field_count = -1;
    memset(desc.name, 0, sizeof(desc.name));
    strcpy(desc.name, "new_struct");
    assert(structs_add(ss, &desc) == -1);
    assert(structs_count(ss) == 2);

    StructsState full;
    structs_init(&full);
    for (int i = 0; i < STRUCTS_MAX; i++) {
        StructDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.name, sizeof(e.name), "s%d", i);
        e.size_bytes = 8;
        e.field_count = 1;
        assert(structs_add(&full, &e) == i);
    }
    StructDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.name, "overflow");
    extra.size_bytes = 8;
    extra.field_count = 1;
    assert(structs_add(&full, &extra) == -1);
    assert(structs_count(&full) == STRUCTS_MAX);
    structs_init(NULL);
    structs_run(NULL);
    structs_cleanup(NULL);
    assert(structs_count(NULL) == 0);
    assert(structs_find(NULL, "x") == NULL);

    for (int i = 0; i < 200; i++) structs_run(ss);
    assert(structs_count(ss) == 2 && ss->packed_count == 2);
}

int main(void) {
    test_variable();
    test_variables();
    test_object();
    test_objects();
    test_struct();
    test_structs();
    printf("variable-cluster handler tests passed\n");
    return 0;
}
