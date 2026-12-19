#include "links.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static LinksState links_state = {0};

static int links_consistent(const LinksState* ls) {
    if (!ls || ls->count < 0) return 0;
    if ((ls->head == NULL) != (ls->tail == NULL)) return 0;
    if ((ls->count == 0) != (ls->head == NULL)) return 0;
    return 1;
}

void links_clear(LinksState* ls) {
    if (!ls) return;
    int remaining = ls->count;
    while (ls->head && remaining > 0) {
        Link* next = ls->head->next;
        link_remove(ls->head);
        free(ls->head);
        ls->head = next;
        remaining--;
    }
    ls->head = NULL;
    ls->tail = NULL;
    ls->count = 0;
}

void links_init(void* state) {
    LinksState* ls = (LinksState*)state;
    if (!ls) return;
    /* Free any recorded nodes instead of leaking them
     * behind a reset count. State must be zeroed or valid. */
    links_clear(ls);
    memset(ls, 0, sizeof(LinksState));
}

void links_run(void* state) {
    /* Ticking links nothing. */
    (void)state;
}

void links_cleanup(void* state) {
    links_init(state);
}

static Link* links_new_node(void* data) {
    Link* l = (Link*)malloc(sizeof(Link));
    if (!l) return NULL;
    memset(l, 0, sizeof(Link));
    link_init(l, data);
    return l;
}

Link* links_push_front(LinksState* ls, void* data) {
    if (!data || !links_consistent(ls) || ls->count >= INT_MAX) {
        return NULL;
    }
    Link* l = links_new_node(data);
    if (!l) return NULL;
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
    if (!data || !links_consistent(ls) || ls->count >= INT_MAX) {
        return NULL;
    }
    Link* l = links_new_node(data);
    if (!l) return NULL;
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
    if (!links_consistent(ls) || !ls->head) return NULL;
    Link* l = ls->head;
    void* data = l->data;
    ls->head = l->next;
    if (ls->head)
        ls->head->prev = NULL;
    else
        ls->tail = NULL;
    l->next = NULL;
    l->prev = NULL;
    link_remove(l);
    free(l);
    ls->count--;
    return data;
}

void* links_pop_back(LinksState* ls) {
    if (!links_consistent(ls) || !ls->tail) return NULL;
    Link* l = ls->tail;
    void* data = l->data;
    ls->tail = l->prev;
    if (ls->tail)
        ls->tail->next = NULL;
    else
        ls->head = NULL;
    l->next = NULL;
    l->prev = NULL;
    link_remove(l);
    free(l);
    ls->count--;
    return data;
}

Link* links_find(LinksState* ls, int id) {
    if (!links_consistent(ls) || id <= 0) return NULL;
    int remaining = ls->count;
    for (Link* l = ls->head; l && remaining > 0; l = l->next) {
        if (l->id == id)
            return l;
        remaining--;
    }
    return NULL;
}

int links_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(LinksReportMsg)) {
        return -1;
    }
    LinksReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.id <= 0 || !links_consistent(&links_state) ||
        links_state.count >= INT_MAX ||
        links_find(&links_state, payload.id) != NULL) {
        return -1; /* duplicate id rejects */
    }
    Link* l = links_new_node(NULL);
    if (!l) return -1;
    l->id = payload.id;
    if (links_state.tail) {
        link_insert_after(links_state.tail, l);
    } else {
        links_state.head = l;
    }
    links_state.tail = l;
    links_state.count++;
    return 0;
}

LinksState* links_module_state(void) {
    return &links_state;
}

Module* links_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "links", &links_state, links_init, links_run,
                      links_cleanup);
    }
    return &m;
}
