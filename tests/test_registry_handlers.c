/* Dummy-handler tranche 30: registry-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a manifest, flag, registration,
 * capability, or setting, and nothing is manifested,
 * flagged, registered, granted, loaded, or saved by
 * message. */
#include "module_manifest.h"
#include "feature_flag.h"
#include "feature_flags.h"
#include "registry.h"
#include "capabilities.h"
#include "config.h"
#include "port.h"

#include <assert.h>
#include <stdint.h>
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

static void reject_all_types(int (*handler)(const Message*),
                             const void* payload, size_t size) {
    Message msg = notify(payload, size);
    msg.type = MSG_REQUEST;
    assert(handler(&msg) == -1);
    msg = notify(payload, size - 1);
    assert(handler(&msg) == -1);
    msg = notify(payload, size);
    msg.size = size + 1;
    assert(handler(&msg) == -1);
    assert(handler(NULL) == -1);
}

static void test_module_manifest(void) {
    ModuleManifestState* mm = module_manifest_module_state();
    module_manifest_init(mm);
    ModuleManifestReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.module_name, "cognition");
    strcpy(good.tier, "experimental");
    strcpy(good.capabilities, "reasoning");
    strcpy(good.dependencies, "knowledge_graph");
    good.enabled = 0; /* reported disabled, not invented enabled */
    Message msg = notify(&good, sizeof(good));
    assert(module_manifest_handle_message(&msg) == 0);
    assert(module_manifest_count(mm) == 1);
    const ModuleManifestEntry* e = module_manifest_get(mm, "cognition");
    assert(e && e->enabled == 0);
    assert(strcmp(e->tier, "experimental") == 0);
    assert(strcmp(e->capabilities, "reasoning") == 0);

    /* Duplicate rejects; state untouched. */
    assert(module_manifest_handle_message(&msg) == -1);
    ModuleManifestReportMsg bad = good;
    strcpy(bad.module_name, "other");
    bad.enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(module_manifest_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.module_name, "other");
    bad.tier[0] = '\0'; /* tier required */
    msg = notify(&bad, sizeof(bad));
    assert(module_manifest_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.module_name, "other");
    bad.capabilities[20] = 'x'; /* garbage past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(module_manifest_handle_message(&msg) == -1);
    assert(module_manifest_count(mm) == 1);
    reject_all_types(module_manifest_handle_message, &good, sizeof(good));

    /* Explicit API: no truncation, NULL fields reject, update
     * preserves reported enabled, count on NULL is -1. */
    char long_name[80];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(module_manifest_set(mm, long_name, "core", "", "") == -1);
    assert(module_manifest_set(mm, "vision", NULL, "", "") == -1);
    assert(module_manifest_set(mm, "cognition", "core", "seeing",
                               "") == 0);
    e = module_manifest_get(mm, "cognition");
    assert(e && e->enabled == 0 && strcmp(e->tier, "core") == 0);
    assert(module_manifest_count(NULL) == -1);
    assert(module_manifest_get(mm, NULL) == NULL);

    for (int i = 0; i < 200; i++) module_manifest_run(mm);
    assert(module_manifest_count(mm) == 1);
    module_manifest_cleanup(mm);
    assert(module_manifest_count(mm) == 0);
}

static void test_feature_flag(void) {
    FeatureFlagState* ff = feature_flag_module_state();
    feature_flag_init(ff);
    assert(feature_flag_descriptor(ff) == NULL);
    FeatureFlagReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "new_planner");
    good.enabled = 1;
    good.experimental = 1;
    Message msg = notify(&good, sizeof(good));
    assert(feature_flag_handle_message(&msg) == 0);
    const FeatureFlagDescriptor* d = feature_flag_descriptor(ff);
    assert(d && d->enabled == 1 && d->experimental == 1);

    FeatureFlagReportMsg bad = good;
    bad.enabled = 2; /* no coercion */
    msg = notify(&bad, sizeof(bad));
    assert(feature_flag_handle_message(&msg) == -1);
    bad = good;
    bad.name[0] = '\0'; /* empty name with flags set */
    msg = notify(&bad, sizeof(bad));
    assert(feature_flag_handle_message(&msg) == -1);
    assert(feature_flag_descriptor(ff)->enabled == 1);
    reject_all_types(feature_flag_handle_message, &good, sizeof(good));

    /* Empty report records no flag defined. */
    FeatureFlagReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(feature_flag_handle_message(&msg) == 0);
    assert(feature_flag_descriptor(ff) == NULL);

    /* Explicit API: redefine resets experimental, invalid
     * define/set change nothing. */
    feature_flag_define(ff, "alpha", 1);
    feature_flag_set_experimental(ff, 1);
    feature_flag_define(ff, "beta", 0);
    d = feature_flag_descriptor(ff);
    assert(d && strcmp(d->name, "beta") == 0 && d->experimental == 0);
    feature_flag_define(ff, "gamma", 2);
    assert(strcmp(feature_flag_descriptor(ff)->name, "beta") == 0);
    feature_flag_set_experimental(ff, 2);
    assert(feature_flag_descriptor(ff)->experimental == 0);
    char long_name[80];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    feature_flag_define(ff, long_name, 1);
    assert(strcmp(feature_flag_descriptor(ff)->name, "beta") == 0);

    for (int i = 0; i < 200; i++) feature_flag_run(ff);
    assert(strcmp(feature_flag_descriptor(ff)->name, "beta") == 0);
    feature_flag_cleanup(ff);
    assert(feature_flag_descriptor(ff) == NULL);
}

static void test_feature_flags(void) {
    FeatureFlagsState* ffs = feature_flags_module_state();
    feature_flags_init(ffs);
    FeatureFlagsReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "planner_v2");
    good.enabled = 1;
    Message msg = notify(&good, sizeof(good));
    assert(feature_flags_handle_message(&msg) == 0);
    assert(ffs->flag_count == 1 && ffs->enabled_count == 1);
    assert(feature_flags_is_enabled(ffs, "planner_v2") == 1);

    /* Duplicate rejects instead of silently replacing. */
    FeatureFlagsReportMsg dup = good;
    dup.enabled = 0;
    msg = notify(&dup, sizeof(dup));
    assert(feature_flags_handle_message(&msg) == -1);
    assert(feature_flags_is_enabled(ffs, "planner_v2") == 1);
    FeatureFlagsReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.experimental = -1;
    msg = notify(&bad, sizeof(bad));
    assert(feature_flags_handle_message(&msg) == -1);
    assert(ffs->flag_count == 1 && ffs->enabled_count == 1);
    reject_all_types(feature_flags_handle_message, &good, sizeof(good));

    /* Explicit API: enabled_count exact on add/set, no tick. */
    FeatureFlagDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    strcpy(descriptor.name, "vision_v2");
    descriptor.enabled = 0;
    assert(feature_flags_add(ffs, &descriptor) == 1);
    assert(ffs->enabled_count == 1);
    assert(feature_flags_add(ffs, &descriptor) == -1);
    descriptor.enabled = 2;
    strcpy(descriptor.name, "bad_flag");
    assert(feature_flags_add(ffs, &descriptor) == -1);
    assert(feature_flags_set_enabled(ffs, "vision_v2", 1) == 0);
    assert(ffs->enabled_count == 2);
    assert(feature_flags_set_enabled(ffs, "vision_v2", 2) == -1);
    assert(feature_flags_set_enabled(ffs, "missing", 1) == -1);
    assert(ffs->enabled_count == 2);

    for (int i = 0; i < 200; i++) feature_flags_run(ffs);
    assert(ffs->flag_count == 2 && ffs->enabled_count == 2);
    feature_flags_cleanup(ffs);
    assert(ffs->flag_count == 0 && ffs->enabled_count == 0);
}

static void test_registry(void) {
    RegistryState* r = registry_module_state();
    registry_init(r);
    RegistryReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "planner");
    strcpy(good.owner, "cognition");
    good.value = 7;
    good.enabled = 0; /* reported disabled */
    Message msg = notify(&good, sizeof(good));
    assert(registry_handle_message(&msg) == 0);
    assert(registry_count(r) == 1);
    assert(registry_has(r, "planner") == 0);
    const RegistryEntry* e = registry_lookup(r, "planner");
    assert(e && e->value == 7 && e->enabled == 0);
    assert(r->duplicate_count == 0);

    /* Duplicate name+owner rejects by message, uncounted. */
    assert(registry_handle_message(&msg) == -1);
    assert(r->duplicate_count == 0 && registry_count(r) == 1);
    RegistryReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.owner[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(registry_handle_message(&msg) == -1);
    reject_all_types(registry_handle_message, &good, sizeof(good));

    /* Explicit API keeps documented duplicate semantics;
     * truncation and coerced flags reject. */
    assert(registry_register(r, "planner", "cognition", 9) == 0);
    assert(r->duplicate_count == 1);
    assert(registry_lookup(r, "planner")->value == 7);
    char long_name[80];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(registry_register(r, long_name, "cognition", 1) == -1);
    assert(registry_set_enabled(r, "planner", 2) == -1);
    assert(registry_set_enabled(r, "planner", 1) == 0);
    assert(registry_has(r, "planner") == 1);
    assert(registry_count(NULL) == -1);

    for (int i = 0; i < 200; i++) registry_run(r);
    assert(registry_count(r) == 1);
    registry_cleanup(r);
    assert(registry_count(r) == 0);
}

static void test_capabilities(void) {
    CapabilitiesState* c = capabilities_module_state();
    capabilities_init(c);
    CapabilitiesReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "plan");
    strcpy(good.module_name, "cognition");
    good.risk_level = 3;
    good.enabled = 0;
    Message msg = notify(&good, sizeof(good));
    assert(capabilities_handle_message(&msg) == 0);
    assert(capabilities_count(c) == 1);
    assert(capabilities_has(c, "plan") == 0);
    assert(strcmp(capabilities_owner(c, "plan"), "cognition") == 0);

    /* Duplicate name rejects even under another owner. */
    CapabilitiesReportMsg dup = good;
    strcpy(dup.module_name, "vision");
    dup.enabled = 1;
    msg = notify(&dup, sizeof(dup));
    assert(capabilities_handle_message(&msg) == -1);
    CapabilitiesReportMsg bad = good;
    strcpy(bad.name, "see");
    bad.risk_level = -1;
    msg = notify(&bad, sizeof(bad));
    assert(capabilities_handle_message(&msg) == -1);
    assert(capabilities_count(c) == 1);
    reject_all_types(capabilities_handle_message, &good, sizeof(good));

    /* Explicit API: negative risk and owner shadowing reject;
     * same-owner duplicate keeps registry semantics. */
    assert(capabilities_register(c, "vision", "plan", 1) == -1);
    assert(capabilities_register(c, "cognition", "plan", 3) == 0);
    assert(capabilities_register(c, "vision", "see", -1) == -1);
    assert(capabilities_set_enabled(c, "plan", 1) == 0);
    assert(capabilities_has(c, "plan") == 1);
    assert(capabilities_count(NULL) == -1);

    for (int i = 0; i < 200; i++) capabilities_run(c);
    assert(capabilities_count(c) == 1);
    capabilities_cleanup(c);
    assert(capabilities_count(c) == 0);
}

static void test_config(void) {
    ConfigState* c = config_module_state();
    config_init(c);
    /* Init invents no defaults, path, or auto-save. */
    assert(c->entry_count == 0 && c->config_path[0] == '\0');
    assert(!c->auto_save && c->last_load == 0 && c->last_save == 0);
    assert(config_get(c, "version") == NULL);

    ConfigReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.key, "tick_ms");
    strcpy(good.value, "25");
    good.modified = 1;
    Message msg = notify(&good, sizeof(good));
    assert(config_handle_message(&msg) == 0);
    assert(c->entry_count == 1);
    assert(strcmp(config_get(c, "tick_ms"), "25") == 0);
    assert(c->entries[0].modified);
    assert(c->config_path[0] == '\0' && c->last_save == 0);

    /* Duplicate key rejects instead of overwriting. */
    ConfigReportMsg dup = good;
    strcpy(dup.value, "99");
    msg = notify(&dup, sizeof(dup));
    assert(config_handle_message(&msg) == -1);
    assert(strcmp(config_get(c, "tick_ms"), "25") == 0);
    ConfigReportMsg bad = good;
    strcpy(bad.key, "other");
    bad.modified = 2;
    msg = notify(&bad, sizeof(bad));
    assert(config_handle_message(&msg) == -1);
    assert(c->entry_count == 1);
    reject_all_types(config_handle_message, &good, sizeof(good));

    /* Explicit API: no truncation; set marks modified. */
    char long_value[100];
    memset(long_value, 'v', sizeof(long_value) - 1);
    long_value[sizeof(long_value) - 1] = '\0';
    assert(config_set(c, "k", long_value) == -1);
    assert(config_set(c, "log_level", "debug") == 0);
    assert(config_save(c, NULL) == -1); /* no invented path */

    /* Save/load round-trip through a real file. */
    const char* path = "tests/test_registry_handlers.conf";
    assert(config_save(c, path) == 0);
    assert(!c->entries[0].modified && c->last_save != 0);
    ConfigState loaded;
    config_init(&loaded);
    assert(config_load(&loaded, path) == 0);
    assert(strcmp(config_get(&loaded, "tick_ms"), "25") == 0);
    assert(!loaded.entries[0].modified && loaded.last_load != 0);
    remove(path);

    /* A malformed file changes nothing. */
    FILE* fp = fopen(path, "w");
    assert(fp != NULL);
    fputs("good=1\nnot-a-pair\n", fp);
    fclose(fp);
    assert(config_load(&loaded, path) == -1);
    assert(config_get(&loaded, "good") == NULL);
    remove(path);

    for (int i = 0; i < 200; i++) config_run(c);
    assert(c->entry_count == 2);
    config_cleanup(c);
    assert(c->entry_count == 0);
}

int main(void) {
    test_module_manifest();
    test_feature_flag();
    test_feature_flags();
    test_registry();
    test_capabilities();
    test_config();
    puts("registry handler tests passed");
    return 0;
}
