#include "spine.h"
#include "memory_safety.h"

#include <string.h>

static SpineState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int spine_field(const char* field, size_t size,
                       int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int spine_count_valid(const SpineState* sp) {
    return sp->entry_count >= 0 &&
           sp->entry_count <= SPINE_MAX_MODULES;
}

static int spine_tier_valid(SpineTier tier) {
    return tier >= SPINE_TIER_UNKNOWN &&
           tier <= SPINE_TIER_DEPRECATED;
}

static SpineEntry* spine_find(SpineState* sp, const char* module_name) {
    for (int i = 0; i < sp->entry_count; i++) {
        if (strcmp(sp->entries[i].module_name, module_name) == 0) {
            return &sp->entries[i];
        }
    }
    return NULL;
}

static void spine_recount(SpineState* sp) {
    sp->core_count = 0;
    sp->support_count = 0;
    sp->experimental_count = 0;
    for (int i = 0; i < sp->entry_count; i++) {
        if (sp->entries[i].tier == SPINE_TIER_CORE) sp->core_count++;
        if (sp->entries[i].tier == SPINE_TIER_SUPPORT) {
            sp->support_count++;
        }
        if (sp->entries[i].tier == SPINE_TIER_EXPERIMENTAL) {
            sp->experimental_count++;
        }
    }
}

void spine_init(void* state_ptr) {
    SpineState* sp = (SpineState*)state_ptr;
    if (!sp) return;
    memset(sp, 0, sizeof(SpineState));

    /* The declared tier classification only; nothing is
     * enabled or advisory by fiat. */
    spine_set_tier(sp, "kernel", SPINE_TIER_CORE);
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
    spine_set_tier(sp, "self_improvement_proposal",
                   SPINE_TIER_SELF_IMPROVEMENT);
    spine_set_tier(sp, "experiments", SPINE_TIER_SELF_IMPROVEMENT);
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
    /* The derived counts are exact on every mutation;
     * ticking classifies and enables nothing. */
    (void)state_ptr;
}

void spine_cleanup(void* state_ptr) {
    SpineState* sp = (SpineState*)state_ptr;
    if (sp) memset(sp, 0, sizeof(*sp));
}

int spine_set_tier(SpineState* sp, const char* module_name,
                   SpineTier tier) {
    if (!sp || !module_name || module_name[0] == '\0' ||
        strlen(module_name) >= SPINE_MODULE_NAME_MAX ||
        !spine_count_valid(sp) || !spine_tier_valid(tier)) {
        return -1;
    }
    SpineEntry* entry = spine_find(sp, module_name);
    if (!entry) {
        if (sp->entry_count >= SPINE_MAX_MODULES) return -1;
        entry = &sp->entries[sp->entry_count++];
        memset(entry, 0, sizeof(*entry));
        safe_strcpy(entry->module_name, module_name,
                    sizeof(entry->module_name));
    }
    entry->tier = tier;
    spine_recount(sp);
    return 0;
}

SpineTier spine_get_tier(SpineState* sp, const char* module_name) {
    if (!sp || !module_name || !spine_count_valid(sp)) {
        return SPINE_TIER_UNKNOWN;
    }
    SpineEntry* entry = spine_find(sp, module_name);
    return entry ? entry->tier : SPINE_TIER_UNKNOWN;
}

int spine_set_enabled(SpineState* sp, const char* module_name,
                      int enabled) {
    if (!sp || !module_name || !spine_count_valid(sp) ||
        (enabled != 0 && enabled != 1)) {
        return -1;
    }
    SpineEntry* entry = spine_find(sp, module_name);
    if (!entry) return -1;
    entry->enabled = enabled;
    return 0;
}

int spine_set_advisory_only(SpineState* sp, const char* module_name,
                            int advisory_only) {
    if (!sp || !module_name || !spine_count_valid(sp) ||
        (advisory_only != 0 && advisory_only != 1)) {
        return -1;
    }
    SpineEntry* entry = spine_find(sp, module_name);
    if (!entry) return -1;
    entry->advisory_only = advisory_only;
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

int spine_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SpineReportMsg)) {
        return -1;
    }
    SpineReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!spine_field(payload.module_name,
                     sizeof(payload.module_name), 0) ||
        !spine_tier_valid((SpineTier)payload.tier) ||
        (payload.enabled != 0 && payload.enabled != 1) ||
        (payload.advisory_only != 0 && payload.advisory_only != 1) ||
        !spine_count_valid(&state) ||
        state.entry_count >= SPINE_MAX_MODULES ||
        spine_find(&state, payload.module_name) != NULL) {
        return -1;
    }
    SpineEntry* entry = &state.entries[state.entry_count++];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->module_name, payload.module_name,
           sizeof(entry->module_name));
    entry->tier = (SpineTier)payload.tier;
    entry->enabled = payload.enabled;
    entry->advisory_only = payload.advisory_only;
    spine_recount(&state);
    return 0;
}

SpineState* spine_module_state(void) {
    return &state;
}

Module* spine_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "spine", &state, spine_init, spine_run,
                      spine_cleanup);
    }
    return &m;
}
