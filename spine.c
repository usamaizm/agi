#include "spine.h"
#include <string.h>

static SpineState state = {0};

static SpineEntry* spine_find_or_add(SpineState* sp, const char* module_name) {
    if (!sp || !module_name) return NULL;
    for (int i = 0; i < sp->entry_count; i++) {
        if (strcmp(sp->entries[i].module_name, module_name) == 0) return &sp->entries[i];
    }
    if (sp->entry_count >= SPINE_MAX_MODULES) return NULL;
    SpineEntry* entry = &sp->entries[sp->entry_count++];
    strncpy(entry->module_name, module_name, sizeof(entry->module_name) - 1);
    entry->module_name[sizeof(entry->module_name) - 1] = '\0';
    entry->tier = SPINE_TIER_UNKNOWN;
    entry->enabled = 1;
    entry->advisory_only = 0;
    return entry;
}

void spine_init(void* state_ptr) {
    SpineState* sp = (SpineState*)state_ptr;
    if (!sp) return;
    memset(sp, 0, sizeof(SpineState));

    spine_set_tier(sp, "microkernel", SPINE_TIER_CORE);
    spine_set_tier(sp, "module", SPINE_TIER_CORE);
    spine_set_tier(sp, "module_registry", SPINE_TIER_CORE);
    spine_set_tier(sp, "context", SPINE_TIER_CORE);
    spine_set_tier(sp, "port", SPINE_TIER_CORE);
    spine_set_tier(sp, "event_bus", SPINE_TIER_CORE);
    spine_set_tier(sp, "scheduler", SPINE_TIER_CORE);

    spine_set_tier(sp, "cognition", SPINE_TIER_COGNITION);
    spine_set_tier(sp, "learning", SPINE_TIER_COGNITION);
    spine_set_tier(sp, "reasoning", SPINE_TIER_COGNITION);
    spine_set_tier(sp, "knowledge", SPINE_TIER_COGNITION);
    spine_set_tier(sp, "memory", SPINE_TIER_COGNITION);

    spine_set_tier(sp, "evaluator", SPINE_TIER_SELF_IMPROVEMENT);
    spine_set_tier(sp, "self_improvement_proposal", SPINE_TIER_SELF_IMPROVEMENT);
    spine_set_tier(sp, "controlled_experiment", SPINE_TIER_SELF_IMPROVEMENT);
    spine_set_tier(sp, "mutation", SPINE_TIER_SELF_IMPROVEMENT);
    spine_set_tier(sp, "patch", SPINE_TIER_SELF_IMPROVEMENT);
    spine_set_tier(sp, "review", SPINE_TIER_SELF_IMPROVEMENT);

    spine_set_tier(sp, "safety", SPINE_TIER_SUPPORT);
    spine_set_tier(sp, "memory_safety", SPINE_TIER_SUPPORT);
    spine_set_tier(sp, "ethics", SPINE_TIER_SUPPORT);
    spine_set_tier(sp, "morals", SPINE_TIER_SUPPORT);
    spine_set_tier(sp, "faith", SPINE_TIER_SUPPORT);
}

void spine_run(void* state_ptr) {
    SpineState* sp = (SpineState*)state_ptr;
    if (!sp) return;
    sp->core_count = 0;
    sp->support_count = 0;
    sp->experimental_count = 0;
    for (int i = 0; i < sp->entry_count; i++) {
        if (sp->entries[i].tier == SPINE_TIER_CORE) sp->core_count++;
        if (sp->entries[i].tier == SPINE_TIER_SUPPORT) sp->support_count++;
        if (sp->entries[i].tier == SPINE_TIER_EXPERIMENTAL) sp->experimental_count++;
    }
}

void spine_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int spine_set_tier(SpineState* sp, const char* module_name, SpineTier tier) {
    SpineEntry* entry = spine_find_or_add(sp, module_name);
    if (!entry) return -1;
    entry->tier = tier;
    return 0;
}

SpineTier spine_get_tier(SpineState* sp, const char* module_name) {
    if (!sp || !module_name) return SPINE_TIER_UNKNOWN;
    for (int i = 0; i < sp->entry_count; i++) {
        if (strcmp(sp->entries[i].module_name, module_name) == 0) return sp->entries[i].tier;
    }
    return SPINE_TIER_UNKNOWN;
}

int spine_set_enabled(SpineState* sp, const char* module_name, int enabled) {
    SpineEntry* entry = spine_find_or_add(sp, module_name);
    if (!entry) return -1;
    entry->enabled = enabled ? 1 : 0;
    return 0;
}

int spine_set_advisory_only(SpineState* sp, const char* module_name, int advisory_only) {
    SpineEntry* entry = spine_find_or_add(sp, module_name);
    if (!entry) return -1;
    entry->advisory_only = advisory_only ? 1 : 0;
    return 0;
}

const char* spine_tier_name(SpineTier tier) {
    switch (tier) {
        case SPINE_TIER_CORE: return "core";
        case SPINE_TIER_COGNITION: return "cognition";
        case SPINE_TIER_SELF_IMPROVEMENT: return "self_improvement";
        case SPINE_TIER_SUPPORT: return "support";
        case SPINE_TIER_EXPERIMENTAL: return "experimental";
        case SPINE_TIER_DEPRECATED: return "deprecated";
        default: return "unknown";
    }
}

SpineState* spine_module_state(void) {
    return &state;
}

Module* spine_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "spine", &state, spine_init, spine_run, spine_cleanup);
    }
    return &m;
}
