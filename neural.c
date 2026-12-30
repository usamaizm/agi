#include "neural.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>

static NeuralState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL, and nonempty. */
static int neural_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int neural_counts_valid(const NeuralState* ns) {
    return ns->node_count >= 0 && ns->node_count <= NEURAL_MAX_NODES &&
           ns->connection_count >= 0 &&
           ns->connection_count <= NEURAL_MAX_CONNECTIONS;
}

static void neural_recount(NeuralState* ns) {
    float total = 0.0f;
    for (int i = 0; i < ns->node_count; i++) {
        total += ns->nodes[i].activation;
    }
    ns->last_total_activation = total;
}

void neural_init(void* state_) {
    NeuralState* ns = (NeuralState*)state_;
    if (!ns) return;
    memset(ns, 0, sizeof(*ns));
}

void neural_run(void* state_) {
    /* Ticking propagates nothing and re-adds no bias. */
    (void)state_;
}

void neural_cleanup(void* state_) {
    neural_init(state_);
}

int neural_add_node(NeuralState* ns, const char* name, float bias) {
    if (!ns || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(ns->nodes[0].name) || !isfinite(bias) ||
        !neural_counts_valid(ns) ||
        ns->node_count >= NEURAL_MAX_NODES) {
        return -1;
    }
    for (int i = 0; i < ns->node_count; i++) {
        if (strcmp(ns->nodes[i].name, name) == 0) return -1;
    }
    NeuralNode* node = &ns->nodes[ns->node_count];
    memset(node, 0, sizeof(*node));
    safe_strcpy(node->name, name, sizeof(node->name));
    node->activation = 0.0f;
    node->bias = bias;
    node->active = 1;
    ns->node_count++;
    neural_recount(ns);
    return ns->node_count - 1;
}

int neural_connect(NeuralState* ns, int from_index, int to_index,
                   float weight) {
    if (!ns || !isfinite(weight) || !neural_counts_valid(ns) ||
        ns->connection_count >= NEURAL_MAX_CONNECTIONS ||
        from_index < 0 || from_index >= ns->node_count ||
        to_index < 0 || to_index >= ns->node_count) {
        return -1;
    }
    for (int i = 0; i < ns->connection_count; i++) {
        if (ns->connections[i].from_index == from_index &&
            ns->connections[i].to_index == to_index) {
            return -1;
        }
    }
    NeuralConnection* c = &ns->connections[ns->connection_count];
    memset(c, 0, sizeof(*c));
    c->from_index = from_index;
    c->to_index = to_index;
    c->weight = weight;
    c->enabled = 1;
    ns->connection_count++;
    return ns->connection_count - 1;
}

int neural_set_activation(NeuralState* ns, int index, float activation) {
    if (!ns || !neural_counts_valid(ns) || index < 0 ||
        index >= ns->node_count || !isfinite(activation) ||
        activation < 0.0f || activation > 1.0f) {
        return -1;
    }
    ns->nodes[index].activation = activation;
    neural_recount(ns);
    return 0;
}

float neural_total_activation(NeuralState* ns) {
    if (!ns) return -1.0f;
    if (!neural_counts_valid(ns)) return -1.0f;
    float total = 0.0f;
    for (int i = 0; i < ns->node_count; i++) {
        total += ns->nodes[i].activation;
    }
    return total;
}

int neural_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NeuralReportMsg)) {
        return -1;
    }
    NeuralReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!neural_field(payload.name, sizeof(payload.name)) ||
        !isfinite(payload.activation) || payload.activation < 0.0f ||
        payload.activation > 1.0f || !isfinite(payload.bias) ||
        (payload.active != 0 && payload.active != 1) ||
        !neural_counts_valid(&state) ||
        state.node_count >= NEURAL_MAX_NODES) {
        return -1;
    }
    for (int i = 0; i < state.node_count; i++) {
        if (strcmp(state.nodes[i].name, payload.name) == 0) return -1;
    }
    NeuralNode* node = &state.nodes[state.node_count];
    memset(node, 0, sizeof(*node));
    memcpy(node->name, payload.name, sizeof(node->name));
    node->activation = payload.activation;
    node->bias = payload.bias;
    node->active = payload.active;
    state.node_count++;
    neural_recount(&state);
    return 0;
}

NeuralState* neural_module_state(void) {
    return &state;
}

Module* neural_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "neural", &state, neural_init, neural_run,
                      neural_cleanup);
    }
    return &m;
}
