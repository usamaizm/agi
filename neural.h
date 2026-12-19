#ifndef NEURAL_H
#define NEURAL_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define NEURAL_MAX_NODES 128
#define NEURAL_MAX_CONNECTIONS 256

typedef struct {
    char name[48];
    float activation;
    float bias;
    int active;
} NeuralNode;

typedef struct {
    int from_index;
    int to_index;
    float weight;
    int enabled;
} NeuralConnection;

typedef struct {
    NeuralNode nodes[NEURAL_MAX_NODES];
    NeuralConnection connections[NEURAL_MAX_CONNECTIONS];
    int node_count;
    int connection_count;
    /* Exact sum of recorded activations, maintained on
     * every recorded change, not only after a tick. */
    float last_total_activation;
} NeuralState;

void neural_init(void* state);
void neural_run(void* state);
void neural_cleanup(void* state);

/* Appends exactly; a name that does not fit whole, a
 * duplicate, or a non-finite bias rejects instead of
 * truncating or shadowing. A new node records activation
 * 0 and active 1 exactly. */
int neural_add_node(NeuralState* ns, const char* name, float bias);
/* Appends exactly; unknown endpoints, a duplicate pair, or
 * a non-finite weight reject. */
int neural_connect(NeuralState* ns, int from_index, int to_index, float weight);
/* Records an activation in finite 0..1 exactly; a value
 * outside rejects instead of clamping. */
int neural_set_activation(NeuralState* ns, int index, float activation);
/* Exact sum of recorded activations (0 when none); -1 on
 * NULL. */
float neural_total_activation(NeuralState* ns);

/* Binary MSG_NOTIFY payload: one producer-reported node
 * appended exactly; nothing is activated, connected, or
 * propagated by message and connections are untouched.
 * activation is finite 0..1, bias finite, active exactly
 * 0/1. last_total_activation is not carried: it is the
 * exact derived sum of recorded activations. */
typedef struct {
    char name[48];    /* zero-padded */
    float activation; /* finite 0..1 */
    float bias;       /* finite */
    int32_t active;   /* exactly 0/1 */
} NeuralReportMsg;

/* Real handler (dummy-handler tranche 37): MSG_NOTIFY
 * NeuralReportMsg appends the producer-reported node
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int neural_handle_message(const Message* msg);

NeuralState* neural_module_state(void);
Module* neural_module(void);

#endif
