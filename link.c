#include "link.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static LinkState state = {0};

void link_init(Link* l, void* data) {
    if (!l || l->next || l->prev || l->data || l->id != 0) {
        return; /* already registered or linked */
    }
    if (state.node_count < 0 || state.node_count >= INT_MAX) return;
    l->next = NULL;
    l->prev = NULL;
    l->data = data;
    l->id = 0;
    state.node_count++;
    state.last_op = LINK_OP_INIT;
}

void link_insert_before(Link* pos, Link* new_node) {
    if (!pos || !new_node || pos == new_node ||
        new_node->next || new_node->prev) {
        return; /* already linked or self-insert */
    }
    new_node->next = pos;
    new_node->prev = pos->prev;
    if (pos->prev)
        pos->prev->next = new_node;
    pos->prev = new_node;
    state.last_op = LINK_OP_INSERT_BEFORE;
}

void link_insert_after(Link* pos, Link* new_node) {
    if (!pos || !new_node || pos == new_node ||
        new_node->next || new_node->prev) {
        return; /* already linked or self-insert */
    }
    new_node->prev = pos;
    new_node->next = pos->next;
    if (pos->next)
        pos->next->prev = new_node;
    pos->next = new_node;
    state.last_op = LINK_OP_INSERT_AFTER;
}

void link_remove(Link* l) {
    if (!l) return;
    if (!l->next && !l->prev && !l->data && l->id == 0) {
        return; /* unregistered: nothing to remove */
    }
    if (l->prev)
        l->prev->next = l->next;
    if (l->next)
        l->next->prev = l->prev;
    l->next = NULL;
    l->prev = NULL;
    l->data = NULL;
    l->id = 0;
    if (state.node_count > 0) state.node_count--;
    state.last_op = LINK_OP_REMOVE;
}

void link_init_module(void* s) {
    LinkState* ls = (LinkState*)s;
    if (!ls) return;
    memset(ls, 0, sizeof(LinkState));
}

void link_run(void* s) {
    /* Ticking links nothing. */
    (void)s;
}

void link_cleanup(void* s) {
    link_init_module(s);
}

int link_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(LinkReportMsg)) {
        return -1;
    }
    LinkReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.node_count < 0 ||
        payload.last_op < LINK_OP_NONE ||
        payload.last_op > LINK_OP_REMOVE ||
        (payload.node_count == 0 &&
         payload.last_op != LINK_OP_NONE &&
         payload.last_op != LINK_OP_REMOVE) ||
        (payload.node_count > 0 && payload.last_op == LINK_OP_NONE)) {
        return -1;
    }
    state.node_count = payload.node_count;
    state.last_op = (long)payload.last_op;
    return 0;
}

LinkState* link_module_state(void) {
    return &state;
}

Module* link_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "link", &state, link_init_module, link_run,
                      link_cleanup);
    }
    return &m;
}
