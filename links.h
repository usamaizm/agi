#ifndef LINKS_H
#define LINKS_H

#include "link.h"

typedef struct {
    Link* head;
    Link* tail;
    int count;
} LinksState;

Link* links_push_front(LinksState* ls, void* data);
Link* links_push_back(LinksState* ls, void* data);
void* links_pop_front(LinksState* ls);
void* links_pop_back(LinksState* ls);
Link* links_find(LinksState* ls, int id);
void links_clear(LinksState* ls);

void links_init(void* state);
void links_run(void* state);
void links_cleanup(void* state);

LinksState* links_module_state(void);
Module* links_module(void);

#endif
