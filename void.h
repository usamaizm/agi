#ifndef VOID_H
#define VOID_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_VOID_NODES 32
#define MAX_VOID_CONNECTIONS 8

typedef struct {
    char label[32];
    float activation;
    time_t last_fired;
} VoidNode;

typedef struct {
    int from;
    int to;
    float weight;
} VoidConnection;

typedef struct {
    VoidNode nodes[MAX_VOID_NODES];
    int node_count;
    VoidConnection connections[MAX_VOID_CONNECTIONS];
    int connection_count;
    float global_inhibition;    /* -1 = unreported */
    float excitation_threshold; /* -1 = unreported */
} VoidState;

void void_init(void* state);
void void_run(void* state);
void void_cleanup(void* state);

/* Records a node exactly, unfired; a duplicate label
 * rejects, and a label that does not fit whole is never
 * truncated into a collision. */
int void_add_node(VoidState* v, const char* label);
int void_connect(VoidState* v, int from, int to, float weight);
void void_fire(VoidState* v, int node_index);
/* Records exactly a finite 0..1 inhibition; any other
 * value records nothing. */
void void_inhibit(VoidState* v, float amount);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * node exactly with inhibition/threshold totals; an empty
 * label records totals only. Totals are -1 (unreported)
 * or finite 0..1; connections are untouched and nothing
 * fires by message. */
typedef struct {
    char label[32];             /* zero-padded; empty = totals only */
    float activation;           /* finite 0..1 */
    int64_t last_fired;         /* >= 0, as reported */
    float global_inhibition;    /* -1 or finite 0..1 */
    float excitation_threshold; /* -1 or finite 0..1 */
} VoidReportMsg;

/* Real handler (dummy-handler tranche 38): MSG_NOTIFY
 * VoidReportMsg appends the producer-reported node
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int void_handle_message(const Message* msg);

VoidState* void_module_state(void);
Module* void_module(void);

#endif
