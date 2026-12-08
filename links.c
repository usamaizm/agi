#include "links.h"
#include <stdlib.h>
#include "context.h"

static LinksState links_state = {0};

void links_init(void* state) {
    (void)state;
}

void links_run(void* state) {
    LinksState* ls = (LinksState*)state;
    if (!ls) return;
    if (ls->count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void links_cleanup(void* state) {
    (void)state;
}

Link* links_push_front(LinksState* ls, void* data) {
    if (!ls) return NULL;
    Link* l = (Link*)malloc(sizeof(Link));
    if (!l) return NULL;
    link_init(l, data);
    if (ls->head) {
        link_insert_before(ls->head, l);
    } else {
        ls->tail = l;
    }
    ls->head = l;
    ls->count++;
    return l;
}

Link* links_push_back(LinksState* ls, void* data) {
    if (!ls) return NULL;
    Link* l = (Link*)malloc(sizeof(Link));
    if (!l) return NULL;
    link_init(l, data);
    if (ls->tail) {
        link_insert_after(ls->tail, l);
    } else {
        ls->head = l;
    }
    ls->tail = l;
    ls->count++;
    return l;
}

void* links_pop_front(LinksState* ls) {
    if (!ls || !ls->head) return NULL;
    Link* l = ls->head;
    void* data = l->data;
    ls->head = l->next;
    if (ls->head)
        ls->head->prev = NULL;
    else
        ls->tail = NULL;
    link_remove(l);
    free(l);
    ls->count--;
    return data;
}

void* links_pop_back(LinksState* ls) {
    if (!ls || !ls->tail) return NULL;
    Link* l = ls->tail;
    void* data = l->data;
    ls->tail = l->prev;
    if (ls->tail)
        ls->tail->next = NULL;
    else
        ls->head = NULL;
    link_remove(l);
    free(l);
    ls->count--;
    return data;
}

Link* links_find(LinksState* ls, int id) {
    if (!ls) return NULL;
    for (Link* l = ls->head; l; l = l->next) {
        if (l->id == id)
            return l;
    }
    return NULL;
}

void links_clear(LinksState* ls) {
    if (!ls) return;
    while (ls->head) {
        Link* next = ls->head->next;
        free(ls->head);
        ls->head = next;
    }
    ls->tail = NULL;
    ls->count = 0;
}

LinksState* links_module_state(void) {
    return &links_state;
}

Module* links_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "links", &links_state, links_init, links_run, links_cleanup);
    }
    return &m;
}
