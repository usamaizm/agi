/* Dummy-handler tranche 19: translation-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a macro, compilation, or activity. */
#include "macro_definition.h"
#include "macro_definitions.h"
#include "translation_unit.h"
#include "translation_units.h"
#include "namespace.h"
#include "namespaces.h"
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

static MacroDefinitionReportMsg good_macro(void) {
    MacroDefinitionReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "MAX_MESSAGE_SIZE");
    strcpy(m.value, "256");
    m.function_like = 0;
    m.parameter_count = 0;
    return m;
}

static TranslationUnitReportMsg good_unit(void) {
    TranslationUnitReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.source_path, "cognition.c");
    m.include_count = 12;
    m.symbol_count = 40;
    m.compiled = 1;
    return m;
}

static NamespaceReportMsg good_namespace(void) {
    NamespaceReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "agi::cognition");
    strcpy(m.parent, "agi");
    m.symbol_count = 25;
    m.active = 1;
    return m;
}

static void test_macro_definition(void) {
    macro_definition_init(macro_definition_module_state());
    MacroDefinitionState* md = macro_definition_module_state();
    assert(!md->initialized && macro_definition_descriptor(md) == NULL);

    MacroDefinitionReportMsg good = good_macro();
    Message msg = notify(&good, sizeof(good));
    assert(macro_definition_handle_message(&msg) == 0);
    const MacroDefinitionDescriptor* d = macro_definition_descriptor(md);
    assert(d && strcmp(d->name, "MAX_MESSAGE_SIZE") == 0);
    assert(strcmp(d->value, "256") == 0);
    assert(d->function_like == 0 && d->parameter_count == 0);

    /* Empty value is a real macro value; function-like shape
     * records exactly. */
    MacroDefinitionReportMsg fn = good;
    memset(fn.name, 0, sizeof(fn.name));
    strcpy(fn.name, "MIN");
    memset(fn.value, 0, sizeof(fn.value));
    fn.function_like = 1;
    fn.parameter_count = 2;
    msg = notify(&fn, sizeof(fn));
    assert(macro_definition_handle_message(&msg) == 0);
    d = macro_definition_descriptor(md);
    assert(d && d->value[0] == '\0' && d->function_like == 1);
    assert(d->parameter_count == 2);

    MacroDefinitionReportMsg bad = fn;
    bad.function_like = 2;
    msg = notify(&bad, sizeof(bad));
    assert(macro_definition_handle_message(&msg) == -1);
    bad = fn; bad.parameter_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(macro_definition_handle_message(&msg) == -1);
    /* Object-like with parameters is inconsistent. */
    bad = fn; bad.function_like = 0;
    msg = notify(&bad, sizeof(bad));
    assert(macro_definition_handle_message(&msg) == -1);
    bad = fn; bad.name[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(macro_definition_handle_message(&msg) == -1);
    bad = fn; bad.name[10] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(macro_definition_handle_message(&msg) == -1);
    bad = fn; memset(bad.name, 'A', sizeof(bad.name)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(macro_definition_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1); /* truncated */
    assert(macro_definition_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_TIMER;
    assert(macro_definition_handle_message(&msg) == -1);
    assert(macro_definition_handle_message(NULL) == -1);
    /* State untouched by every rejection. */
    d = macro_definition_descriptor(md);
    assert(d && strcmp(d->name, "MIN") == 0 && d->parameter_count == 2);

    /* Explicit API: define resets stale shape, over-long
     * names/values reject instead of truncating, setters
     * validate and never coerce. */
    macro_definition_define(md, "AGI_OK", "0");
    d = macro_definition_descriptor(md);
    assert(d && d->function_like == 0 && d->parameter_count == 0);
    macro_definition_set_function_like(md, 1, 3);
    assert(macro_definition_descriptor(md)->parameter_count == 3);
    macro_definition_set_function_like(md, 7, 3);
    assert(macro_definition_descriptor(md)->function_like == 1);
    macro_definition_set_function_like(md, 0, 3);
    assert(macro_definition_descriptor(md)->function_like == 1);
    char long_name[MACRO_DEFINITION_NAME_MAX + 8];
    memset(long_name, 'B', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    macro_definition_define(md, long_name, "1");
    assert(strcmp(macro_definition_descriptor(md)->name, "AGI_OK") == 0);
    char long_value[MACRO_DEFINITION_VALUE_MAX + 8];
    memset(long_value, '9', sizeof(long_value) - 1);
    long_value[sizeof(long_value) - 1] = '\0';
    macro_definition_define(md, "BIG", long_value);
    assert(strcmp(macro_definition_descriptor(md)->name, "AGI_OK") == 0);
    macro_definition_define(md, "", "1");
    assert(strcmp(macro_definition_descriptor(md)->name, "AGI_OK") == 0);
    macro_definition_define(NULL, "X", "1");
    macro_definition_set_function_like(NULL, 1, 1);
    assert(macro_definition_descriptor(NULL) == NULL);
    macro_definition_init(NULL);
    macro_definition_cleanup(NULL);

    for (int i = 0; i < 200; i++) macro_definition_run(md);
    d = macro_definition_descriptor(md);
    assert(d && strcmp(d->name, "AGI_OK") == 0);
    assert(d->function_like == 1 && d->parameter_count == 3);
}

static void test_macro_definitions(void) {
    macro_definitions_init(macro_definitions_module_state());
    MacroDefinitionsState* mds = macro_definitions_module_state();
    assert(macro_definitions_count(mds) == 0);
    assert(mds->function_like_count == 0);

    MacroDefinitionReportMsg good = good_macro();
    Message msg = notify(&good, sizeof(good));
    assert(macro_definitions_handle_message(&msg) == 0);
    assert(macro_definitions_count(mds) == 1);
    assert(mds->function_like_count == 0);
    const MacroDefinitionDescriptor* d =
        macro_definitions_find(mds, "MAX_MESSAGE_SIZE");
    assert(d && strcmp(d->value, "256") == 0);

    /* Duplicate name rejects instead of silently replacing. */
    MacroDefinitionReportMsg dup = good;
    strcpy(dup.value, "512");
    msg = notify(&dup, sizeof(dup));
    assert(macro_definitions_handle_message(&msg) == -1);
    assert(macro_definitions_count(mds) == 1);
    assert(strcmp(macro_definitions_find(mds, "MAX_MESSAGE_SIZE")->value,
                  "256") == 0);

    MacroDefinitionReportMsg fn = good;
    memset(fn.name, 0, sizeof(fn.name));
    strcpy(fn.name, "MIN");
    fn.function_like = 1;
    fn.parameter_count = 2;
    msg = notify(&fn, sizeof(fn));
    assert(macro_definitions_handle_message(&msg) == 0);
    /* Derived count exact on append, not only after a tick. */
    assert(mds->function_like_count == 1);

    MacroDefinitionReportMsg bad = fn;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "OTHER");
    bad.parameter_count = -2;
    msg = notify(&bad, sizeof(bad));
    assert(macro_definitions_handle_message(&msg) == -1);
    assert(macro_definitions_count(mds) == 2);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_TIMER;
    assert(macro_definitions_handle_message(&msg) == -1);

    /* Explicit add validates exactly. */
    MacroDefinitionDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "MAX");
    desc.function_like = 1;
    desc.parameter_count = 2;
    assert(macro_definitions_add(mds, &desc) == 2);
    assert(mds->function_like_count == 2);
    assert(macro_definitions_add(mds, &desc) == -1); /* duplicate */
    desc.name[0] = '\0';
    assert(macro_definitions_add(mds, &desc) == -1);
    assert(macro_definitions_add(NULL, &desc) == -1);
    assert(macro_definitions_add(mds, NULL) == -1);
    assert(macro_definitions_find(mds, "NOPE") == NULL);
    assert(macro_definitions_count(NULL) == 0);

    /* Full table rejects. */
    MacroDefinitionsState full;
    macro_definitions_init(&full);
    for (int i = 0; i < MACRO_DEFINITIONS_MAX; i++) {
        memset(&desc, 0, sizeof(desc));
        snprintf(desc.name, sizeof(desc.name), "M%d", i);
        assert(macro_definitions_add(&full, &desc) == i);
    }
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "ONE_MORE");
    assert(macro_definitions_add(&full, &desc) == -1);
    assert(macro_definitions_count(&full) == MACRO_DEFINITIONS_MAX);

    for (int i = 0; i < 200; i++) macro_definitions_run(mds);
    assert(macro_definitions_count(mds) == 3);
    assert(mds->function_like_count == 2);
}

static void test_translation_unit(void) {
    translation_unit_init(translation_unit_module_state());
    TranslationUnitState* tu = translation_unit_module_state();
    assert(!tu->initialized && translation_unit_descriptor(tu) == NULL);

    TranslationUnitReportMsg good = good_unit();
    Message msg = notify(&good, sizeof(good));
    assert(translation_unit_handle_message(&msg) == 0);
    const TranslationUnitDescriptor* d = translation_unit_descriptor(tu);
    assert(d && strcmp(d->source_path, "cognition.c") == 0);
    assert(d->include_count == 12 && d->symbol_count == 40);
    assert(d->compiled == 1);

    TranslationUnitReportMsg bad = good;
    bad.include_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(translation_unit_handle_message(&msg) == -1);
    bad = good; bad.symbol_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(translation_unit_handle_message(&msg) == -1);
    bad = good; bad.compiled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(translation_unit_handle_message(&msg) == -1);
    bad = good; bad.source_path[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(translation_unit_handle_message(&msg) == -1);
    bad = good; bad.source_path[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(translation_unit_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(translation_unit_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_TIMER;
    assert(translation_unit_handle_message(&msg) == -1);
    assert(translation_unit_handle_message(NULL) == -1);
    d = translation_unit_descriptor(tu);
    assert(d && d->compiled == 1 && d->symbol_count == 40);

    /* Explicit API: define resets stale counts/flag. */
    translation_unit_define(tu, "kernel.c");
    d = translation_unit_descriptor(tu);
    assert(d && d->include_count == 0 && d->symbol_count == 0);
    assert(d->compiled == 0);
    translation_unit_set_counts(tu, 5, 9);
    translation_unit_set_counts(tu, -1, 9);
    assert(translation_unit_descriptor(tu)->include_count == 5);
    translation_unit_set_compiled(tu, 1);
    translation_unit_set_compiled(tu, 3);
    assert(translation_unit_descriptor(tu)->compiled == 1);
    char long_path[TRANSLATION_UNIT_PATH_MAX + 8];
    memset(long_path, 'p', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = '\0';
    translation_unit_define(tu, long_path);
    assert(strcmp(translation_unit_descriptor(tu)->source_path,
                  "kernel.c") == 0);
    translation_unit_define(NULL, "x.c");
    translation_unit_set_counts(NULL, 1, 1);
    translation_unit_set_compiled(NULL, 1);
    assert(translation_unit_descriptor(NULL) == NULL);
    translation_unit_init(NULL);
    translation_unit_cleanup(NULL);

    for (int i = 0; i < 200; i++) translation_unit_run(tu);
    d = translation_unit_descriptor(tu);
    assert(d && d->compiled == 1 && d->include_count == 5);
}

static void test_translation_units(void) {
    translation_units_init(translation_units_module_state());
    TranslationUnitsState* tus = translation_units_module_state();
    assert(translation_units_count(tus) == 0 && tus->compiled_count == 0);

    TranslationUnitReportMsg good = good_unit();
    Message msg = notify(&good, sizeof(good));
    assert(translation_units_handle_message(&msg) == 0);
    assert(translation_units_count(tus) == 1);
    assert(tus->compiled_count == 1);

    TranslationUnitReportMsg dup = good;
    dup.compiled = 0;
    msg = notify(&dup, sizeof(dup));
    assert(translation_units_handle_message(&msg) == -1);
    assert(translation_units_count(tus) == 1);
    assert(translation_units_find(tus, "cognition.c")->compiled == 1);

    TranslationUnitReportMsg second = good;
    memset(second.source_path, 0, sizeof(second.source_path));
    strcpy(second.source_path, "kernel.c");
    second.compiled = 0;
    msg = notify(&second, sizeof(second));
    assert(translation_units_handle_message(&msg) == 0);
    assert(translation_units_count(tus) == 2);
    assert(tus->compiled_count == 1);

    TranslationUnitReportMsg bad = second;
    memset(bad.source_path, 0, sizeof(bad.source_path));
    strcpy(bad.source_path, "other.c");
    bad.symbol_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(translation_units_handle_message(&msg) == -1);
    assert(translation_units_count(tus) == 2);

    TranslationUnitDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.source_path, "bus.c");
    desc.compiled = 1;
    assert(translation_units_add(tus, &desc) == 2);
    assert(tus->compiled_count == 2);
    assert(translation_units_add(tus, &desc) == -1);
    desc.compiled = 5;
    strcpy(desc.source_path, "new.c");
    assert(translation_units_add(tus, &desc) == -1);
    assert(translation_units_add(NULL, &desc) == -1);
    assert(translation_units_add(tus, NULL) == -1);
    assert(translation_units_find(tus, "nope.c") == NULL);
    assert(translation_units_count(NULL) == 0);

    TranslationUnitsState full;
    translation_units_init(&full);
    for (int i = 0; i < TRANSLATION_UNITS_MAX; i++) {
        memset(&desc, 0, sizeof(desc));
        snprintf(desc.source_path, sizeof(desc.source_path), "u%d.c", i);
        assert(translation_units_add(&full, &desc) == i);
    }
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.source_path, "one_more.c");
    assert(translation_units_add(&full, &desc) == -1);

    for (int i = 0; i < 200; i++) translation_units_run(tus);
    assert(translation_units_count(tus) == 3);
    assert(tus->compiled_count == 2);
}

static void test_namespace(void) {
    namespace_init(namespace_module_state());
    NamespaceState* ns = namespace_module_state();
    assert(!ns->initialized && namespace_descriptor(ns) == NULL);

    NamespaceReportMsg good = good_namespace();
    Message msg = notify(&good, sizeof(good));
    assert(namespace_handle_message(&msg) == 0);
    const NamespaceDescriptor* d = namespace_descriptor(ns);
    assert(d && strcmp(d->name, "agi::cognition") == 0);
    assert(strcmp(d->parent, "agi") == 0);
    assert(d->symbol_count == 25 && d->active == 1);

    /* Empty parent is the root. */
    NamespaceReportMsg root = good;
    memset(root.name, 0, sizeof(root.name));
    strcpy(root.name, "agi");
    memset(root.parent, 0, sizeof(root.parent));
    root.active = 0;
    msg = notify(&root, sizeof(root));
    assert(namespace_handle_message(&msg) == 0);
    d = namespace_descriptor(ns);
    assert(d && d->parent[0] == '\0' && d->active == 0);

    NamespaceReportMsg bad = root;
    bad.symbol_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(namespace_handle_message(&msg) == -1);
    bad = root; bad.active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(namespace_handle_message(&msg) == -1);
    bad = root; bad.name[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(namespace_handle_message(&msg) == -1);
    bad = root; bad.parent[5] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(namespace_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(namespace_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_TIMER;
    assert(namespace_handle_message(&msg) == -1);
    assert(namespace_handle_message(NULL) == -1);
    d = namespace_descriptor(ns);
    assert(d && strcmp(d->name, "agi") == 0 && d->symbol_count == 25);

    /* Explicit API: define resets stale count/activity and
     * invents no activity; NULL parent is the root. */
    namespace_define(ns, "agi::memory", "agi");
    d = namespace_descriptor(ns);
    assert(d && d->symbol_count == 0 && d->active == 0);
    namespace_set_symbol_count(ns, 7);
    namespace_set_symbol_count(ns, -1);
    assert(namespace_descriptor(ns)->symbol_count == 7);
    namespace_define(ns, "agi", NULL);
    d = namespace_descriptor(ns);
    assert(d && d->parent[0] == '\0' && d->symbol_count == 0);
    char long_name[NAMESPACE_NAME_MAX + 8];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    namespace_define(ns, long_name, NULL);
    assert(strcmp(namespace_descriptor(ns)->name, "agi") == 0);
    namespace_define(ns, "agi::x", long_name);
    assert(strcmp(namespace_descriptor(ns)->name, "agi") == 0);
    namespace_define(NULL, "x", NULL);
    namespace_set_symbol_count(NULL, 1);
    assert(namespace_descriptor(NULL) == NULL);
    namespace_init(NULL);
    namespace_cleanup(NULL);

    for (int i = 0; i < 200; i++) namespace_run(ns);
    d = namespace_descriptor(ns);
    assert(d && strcmp(d->name, "agi") == 0 && d->active == 0);
}

static void test_namespaces(void) {
    namespaces_init(namespaces_module_state());
    NamespacesState* ns = namespaces_module_state();
    assert(namespaces_count(ns) == 0 && ns->active_count == 0);

    NamespaceReportMsg good = good_namespace();
    Message msg = notify(&good, sizeof(good));
    assert(namespaces_handle_message(&msg) == 0);
    assert(namespaces_count(ns) == 1 && ns->active_count == 1);

    NamespaceReportMsg dup = good;
    dup.active = 0;
    msg = notify(&dup, sizeof(dup));
    assert(namespaces_handle_message(&msg) == -1);
    assert(namespaces_count(ns) == 1);
    assert(namespaces_find(ns, "agi::cognition")->active == 1);

    NamespaceReportMsg root = good;
    memset(root.name, 0, sizeof(root.name));
    strcpy(root.name, "agi");
    memset(root.parent, 0, sizeof(root.parent));
    root.active = 0;
    msg = notify(&root, sizeof(root));
    assert(namespaces_handle_message(&msg) == 0);
    assert(namespaces_count(ns) == 2 && ns->active_count == 1);

    NamespaceReportMsg bad = root;
    strcpy(bad.name, "agi::other");
    bad.active = 9;
    msg = notify(&bad, sizeof(bad));
    assert(namespaces_handle_message(&msg) == -1);
    assert(namespaces_count(ns) == 2);

    NamespaceDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "agi::memory");
    strcpy(desc.parent, "agi");
    desc.active = 1;
    assert(namespaces_add(ns, &desc) == 2);
    assert(ns->active_count == 2);
    assert(namespaces_add(ns, &desc) == -1);
    desc.symbol_count = -1;
    memset(desc.name, 0, sizeof(desc.name));
    strcpy(desc.name, "agi::new");
    assert(namespaces_add(ns, &desc) == -1);
    assert(namespaces_add(NULL, &desc) == -1);
    assert(namespaces_add(ns, NULL) == -1);
    assert(namespaces_find(ns, "nope") == NULL);
    assert(namespaces_count(NULL) == 0);

    NamespacesState full;
    namespaces_init(&full);
    for (int i = 0; i < NAMESPACES_MAX; i++) {
        memset(&desc, 0, sizeof(desc));
        snprintf(desc.name, sizeof(desc.name), "ns%d", i);
        assert(namespaces_add(&full, &desc) == i);
    }
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "one_more");
    assert(namespaces_add(&full, &desc) == -1);

    for (int i = 0; i < 200; i++) namespaces_run(ns);
    assert(namespaces_count(ns) == 3 && ns->active_count == 2);
}

int main(void) {
    test_macro_definition();
    test_macro_definitions();
    test_translation_unit();
    test_translation_units();
    test_namespace();
    test_namespaces();
    printf("translation handler tests passed\n");
    return 0;
}
