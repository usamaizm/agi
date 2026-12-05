#include "routing_table.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static RoutingTableState state = {0};

void routing_table_init(void* state_ptr) {
    RoutingTableState* rt = (RoutingTableState*)state_ptr;
    if (!rt) return;
    memset(rt, 0, sizeof(RoutingTableState));
}

void routing_table_run(void* state_ptr) {
    RoutingTableState* rt = (RoutingTableState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!rt || !ctx) return;
    if (rt->rule_count > 0 && rand() % 100 < 10) {
        emit_action(ctx, ACTION_REWARD, 0.02f, 0);
    }
}

void routing_table_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int routing_table_allow(RoutingTableState* rt, const char* source, const char* target, const char* signal_type, int allowed, int advisory_only) {
    if (!rt || !source || !target || !signal_type || rt->rule_count >= ROUTING_TABLE_MAX) return -1;
    RoutingRule* r = &rt->rules[rt->rule_count++];
    strncpy(r->source, source, sizeof(r->source) - 1);
    r->source[sizeof(r->source) - 1] = '\0';
    strncpy(r->target, target, sizeof(r->target) - 1);
    r->target[sizeof(r->target) - 1] = '\0';
    strncpy(r->signal_type, signal_type, sizeof(r->signal_type) - 1);
    r->signal_type[sizeof(r->signal_type) - 1] = '\0';
    r->allowed = allowed ? 1 : 0;
    r->advisory_only = advisory_only ? 1 : 0;
    return rt->rule_count - 1;
}

int routing_table_is_allowed(RoutingTableState* rt, const char* source, const char* target, const char* signal_type) {
    if (!rt || !source || !target || !signal_type) return 0;
    for (int i = 0; i < rt->rule_count; i++) {
        RoutingRule* r = &rt->rules[i];
        if (strcmp(r->source, source) == 0 && strcmp(r->target, target) == 0 && strcmp(r->signal_type, signal_type) == 0) {
            return r->allowed;
        }
    }
    return 0;
}

RoutingTableState* routing_table_module_state(void) {
    return &state;
}

Module* routing_table_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "routing_table", &state, routing_table_init, routing_table_run, routing_table_cleanup);
    }
    return &m;
}

