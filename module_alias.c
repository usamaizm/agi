#include "module_alias.h"

#include <string.h>

/* Slice-1 alias table. Evidence: keystone audit appendix at
 * de99fec — every alias and canonical below is candidate-merge
 * with zero production symbol callers; singular form is the
 * canonical sibling. Report IDs are base + table index. */
static const ModuleAlias ALIASES[] = {
    {"compounds", "compound", MODULE_ALIAS_ID_BASE + 0},
    {"containers", "container", MODULE_ALIAS_ID_BASE + 1},
    {"contracts", "contract", MODULE_ALIAS_ID_BASE + 2},
    {"dependencies", "dependency", MODULE_ALIAS_ID_BASE + 3},
    {"functions", "function", MODULE_ALIAS_ID_BASE + 4},
    {"mutations", "mutation", MODULE_ALIAS_ID_BASE + 5},
    {"objects", "object", MODULE_ALIAS_ID_BASE + 6},
    {"pipelines", "pipeline", MODULE_ALIAS_ID_BASE + 7},
    {"snapshots", "snapshot", MODULE_ALIAS_ID_BASE + 8},
    {"symbols", "symbol", MODULE_ALIAS_ID_BASE + 9},
    {"tokens", "token", MODULE_ALIAS_ID_BASE + 10},
    {"types", "type", MODULE_ALIAS_ID_BASE + 11},
    {"values", "value", MODULE_ALIAS_ID_BASE + 12},
    {"variables", "variable", MODULE_ALIAS_ID_BASE + 13},
    {"compiler", "compile", MODULE_ALIAS_ID_BASE + 14},
    {"compiling", "compile", MODULE_ALIAS_ID_BASE + 15},
    {"jump", "branch", MODULE_ALIAS_ID_BASE + 16},
};

#define ALIAS_COUNT (sizeof(ALIASES) / sizeof(ALIASES[0]))

size_t module_alias_count(void) { return ALIAS_COUNT; }

const ModuleAlias* module_alias_at(size_t index) {
    if (index >= ALIAS_COUNT) return NULL;
    return &ALIASES[index];
}

const char* module_alias_resolve(const char* name) {
    if (!name) return NULL;
    for (size_t i = 0; i < ALIAS_COUNT; i++) {
        if (strcmp(name, ALIASES[i].alias) == 0)
            return ALIASES[i].canonical;
    }
    return NULL;
}

int module_alias_is_alias(const char* name) {
    return module_alias_resolve(name) != NULL;
}

int module_alias_is_canonical(const char* name) {
    if (!name) return 0;
    for (size_t i = 0; i < ALIAS_COUNT; i++) {
        if (strcmp(name, ALIASES[i].canonical) == 0) return 1;
    }
    return 0;
}

const char* module_alias_canonicalize(const char* name) {
    const char* resolved = module_alias_resolve(name);
    if (resolved) return resolved;
    if (module_alias_is_canonical(name)) return name;
    return NULL;
}

int module_alias_table_valid(void) {
    for (size_t i = 0; i < ALIAS_COUNT; i++) {
        const ModuleAlias* a = &ALIASES[i];
        if (!a->alias || !a->canonical) return 0;
        if (strcmp(a->alias, a->canonical) == 0) return 0;
        if (a->report_id != MODULE_ALIAS_ID_BASE + (uint32_t)i)
            return 0;
        if (a->report_id > NODE_BUS_ID_MAX) return 0;
        /* error/errors both stay; neither may appear here. */
        if (strcmp(a->alias, "error") == 0 ||
            strcmp(a->alias, "errors") == 0 ||
            strcmp(a->canonical, "error") == 0 ||
            strcmp(a->canonical, "errors") == 0)
            return 0;
        for (size_t j = 0; j < ALIAS_COUNT; j++) {
            if (i == j) continue;
            if (strcmp(a->alias, ALIASES[j].alias) == 0) return 0;
            if (a->report_id == ALIASES[j].report_id) return 0;
            /* No chains: an alias is never a canonical. */
            if (strcmp(a->alias, ALIASES[j].canonical) == 0)
                return 0;
        }
    }
    return 1;
}

int module_alias_descriptor(const char* alias, NodeBusHandler handler,
                            void* state, uint32_t* rx_id_storage,
                            NodeBusDescriptor* out) {
    if (!alias || !handler || !rx_id_storage || !out) return -1;
    for (size_t i = 0; i < ALIAS_COUNT; i++) {
        if (strcmp(alias, ALIASES[i].alias) != 0) continue;
        *rx_id_storage = ALIASES[i].report_id;
        out->name = ALIASES[i].alias;
        out->version_major = NODE_BUS_PROTOCOL_MAJOR;
        out->version_minor = 0;
        out->tx_ids = NULL; /* an alias never produces */
        out->tx_count = 0;
        out->rx_ids = rx_id_storage;
        out->rx_count = 1;
        out->capabilities = NODE_BUS_CAP_CONSUME;
        out->transport = NODE_BUS_TRANSPORT_IN_PROCESS;
        out->handler = handler;
        out->state = state;
        out->run = NULL;
        return 0;
    }
    return -1;
}
