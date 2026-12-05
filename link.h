#ifndef LINK_H
#define LINK_H

#include "module.h"
#include <stddef.h>

#ifndef container_of
#define container_of(ptr, type, member) \
    ((type*)((char*)(ptr) - offsetof(type, member)))
#endif

typedef struct {
    int node_count;
    long last_op;
} LinkState;

typedef struct Link {
    struct Link* next;
    struct Link* prev;
    void* data;
    int id;
} Link;

void link_init(Link* l, void* data);
void link_insert_before(Link* pos, Link* new_node);
void link_insert_after(Link* pos, Link* new_node);
void link_remove(Link* l);

void link_init_module(void* state);
void link_run(void* state);
void link_cleanup(void* state);
LinkState* link_module_state(void);
Module* link_module(void);

#endif
