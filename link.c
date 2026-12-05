#include "link.h"
#include <stddef.h>
#include "context.h"

static LinkState state = {0};

void link_init(Link* l, void* data) {
    if (!l) return;
    l->next = NULL;
    l->prev = NULL;
    l->data = data;
    l->id = 0;
    state.node_count++;
    state.last_op = 0;
}

void link_insert_before(Link* pos, Link* new_node) {
    if (!pos || !new_node) return;
    new_node->next = pos;
    new_node->prev = pos->prev;
    if (pos->prev)
        pos->prev->next = new_node;
    pos->prev = new_node;
    state.node_count++;
    state.last_op = 0;
}

void link_insert_after(Link* pos, Link* new_node) {
    if (!pos || !new_node) return;
    new_node->prev = pos;
    new_node->next = pos->next;
    if (pos->next)
        pos->next->prev = new_node;
    pos->next = new_node;
    state.node_count++;
    state.last_op = 0;
}

void link_remove(Link* l) {
    if (!l) return;
    if (l->prev)
        l->prev->next = l->next;
    if (l->next)
        l->next->prev = l->prev;
    l->next = NULL;
    l->prev = NULL;
    state.node_count--;
    state.last_op = 0;
}

void link_init_module(void* s) {
    (void)s;
}

void link_run(void* s) {
    LinkState* ls = (LinkState*)s;
    if (!ls) return;
    if (ls->node_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void link_cleanup(void* s) {
    (void)s;
}

LinkState* link_module_state(void) {
    return &state;
}

Module* link_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "link", &state, link_init_module, link_run, link_cleanup);
    }
    return &m;
}
