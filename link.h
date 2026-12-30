#ifndef LINK_H
#define LINK_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#ifndef container_of
#define container_of(ptr, type, member) \
    ((type*)((char*)(ptr) - offsetof(type, member)))
#endif

/* last_op records the last link operation exactly. */
#define LINK_OP_NONE 0
#define LINK_OP_INIT 1
#define LINK_OP_INSERT_BEFORE 2
#define LINK_OP_INSERT_AFTER 3
#define LINK_OP_REMOVE 4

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

/* node_count counts nodes registered by link_init minus
 * nodes unregistered by link_remove; inserting an already
 * registered node does not count it again. Initializing a
 * linked node, inserting a linked or self node, and
 * removing an unregistered node are no-ops, so the count
 * never double-counts or goes negative. A fresh node must
 * be zeroed before link_init; a sole NULL-data node is
 * indistinguishable from a fresh one. */
void link_init(Link* l, void* data);
void link_insert_before(Link* pos, Link* new_node);
void link_insert_after(Link* pos, Link* new_node);
void link_remove(Link* l);

void link_init_module(void* state);
void link_run(void* state);
void link_cleanup(void* state);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is linked by message.
 * node_count >= 0 and last_op in range; no nodes means
 * last_op is LINK_OP_NONE or LINK_OP_REMOVE, and a
 * nonzero node_count carries a nonzero last_op. */
typedef struct {
    int32_t node_count;
    int64_t last_op;
} LinkReportMsg;

/* Real handler (dummy-handler tranche 33): MSG_NOTIFY
 * LinkReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
#define LINK_CMD_MAGIC 0x4C4E4B31u
#define LINK_CMD_POOL_NODES 16
typedef enum { LINK_CMD_ALLOC=1, LINK_CMD_INSERT_AFTER=2,
               LINK_CMD_INSERT_BEFORE=3, LINK_CMD_REMOVE=4,
               LINK_CMD_QUERY_COUNT=5 } LinkCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t node;
                 int32_t anchor; int32_t expected; } LinkCmdMsg;
/* Tranche 9: MSG_REQUEST operations on a module-owned pool of
 * 16 nodes (ids 1..16): alloc / insert-after / insert-before /
 * remove / query-count (0 iff node_count is expected). Mutating
 * ops reject when the recorded totals disagree with the pool
 * (e.g. after report-sync overwrote them). Remote rejects. */
int link_handle_message(const Message* msg);

LinkState* link_module_state(void);
Module* link_module(void);

#endif
