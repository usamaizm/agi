#ifndef ROUTING_TABLE_H
#define ROUTING_TABLE_H

#include "module.h"

#define ROUTING_TABLE_MAX 256

typedef struct {
    char source[64];
    char target[64];
    char signal_type[32];
    int allowed;
    int advisory_only;
} RoutingRule;

typedef struct {
    RoutingRule rules[ROUTING_TABLE_MAX];
    int rule_count;
} RoutingTableState;

void routing_table_init(void* state);
void routing_table_run(void* state);
void routing_table_cleanup(void* state);

int routing_table_allow(RoutingTableState* rt, const char* source, const char* target, const char* signal_type, int allowed, int advisory_only);
int routing_table_is_allowed(RoutingTableState* rt, const char* source, const char* target, const char* signal_type);

RoutingTableState* routing_table_module_state(void);
Module* routing_table_module(void);

#endif

