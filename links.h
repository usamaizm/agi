#ifndef LINKS_H
#define LINKS_H

#include "link.h"
#include <stdint.h>

/* count is the exact list length; head/tail are NULL
 * exactly while count is 0. Operations on an inconsistent
 * state refuse rather than walking it. */
typedef struct {
    Link* head;
    Link* tail;
    int count;
} LinksState;

/* Push stores non-NULL data exactly (NULL data would be
 * indistinguishable from an empty pop); pop returns the
 * stored data, NULL for an empty list or a producer-
 * reported node whose data was never reported. Find
 * matches producer-reported ids only: id <= 0 never
 * matches. Clear frees every node and unregisters it. */
Link* links_push_front(LinksState* ls, void* data);
Link* links_push_back(LinksState* ls, void* data);
void* links_pop_front(LinksState* ls);
void* links_pop_back(LinksState* ls);
Link* links_find(LinksState* ls, int id);
void links_clear(LinksState* ls);

void links_init(void* state);
void links_run(void* state);
void links_cleanup(void* state);

/* Binary MSG_NOTIFY payload: one producer-reported node,
 * appended at the tail exactly; its data was not reported
 * so none is recorded. id > 0; a duplicate id rejects. */
typedef struct {
    int32_t id;
} LinksReportMsg;

/* Real handler (dummy-handler tranche 33): MSG_NOTIFY
 * LinksReportMsg appends the producer-reported node
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int links_handle_message(const Message* msg);

LinksState* links_module_state(void);
Module* links_module(void);

#endif
