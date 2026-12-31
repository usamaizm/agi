#include "void.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>
#include <time.h>

static VoidState void_state = {0};

static int void_field(const char* field, size_t size,
                      int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int void_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

static int void_unit_or_unreported(float value) {
    return value == -1.0f || void_unit(value);
}

static int void_counts_valid(const VoidState* v) {
    return v->node_count >= 0 && v->node_count <= MAX_VOID_NODES &&
           v->connection_count >= 0 &&
           v->connection_count <= MAX_VOID_CONNECTIONS;
}

void void_init(void* state_) {
    VoidState* v = (VoidState*)state_;
    if (!v) return;
    memset(v, 0, sizeof(*v));
    v->global_inhibition = -1.0f;    /* unreported */
    v->excitation_threshold = -1.0f; /* unreported */
}

void void_run(void* state_) {
    /* Ticking fires nothing, stamps no firing, and decays
     * no activation. */
    (void)state_;
}

void void_cleanup(void* state_) {
    void_init(state_);
}

int void_add_node(VoidState* v, const char* label) {
    if (!v || !label || label[0] == '\0' ||
        strlen(label) >= sizeof(v->nodes[0].label) ||
        !void_counts_valid(v) || v->node_count >= MAX_VOID_NODES) {
        return -1;
    }
    for (int i = 0; i < v->node_count; i++) {
        if (strcmp(v->nodes[i].label, label) == 0) return -1;
    }
    VoidNode* n = &v->nodes[v->node_count];
    memset(n, 0, sizeof(*n));
    safe_strcpy(n->label, label, sizeof(n->label));
    v->node_count++;
    return v->node_count - 1;
}

int void_connect(VoidState* v, int from, int to, float weight) {
    if (!v || !void_counts_valid(v) || from < 0 ||
        from >= v->node_count || to < 0 || to >= v->node_count ||
        !isfinite(weight) ||
        v->connection_count >= MAX_VOID_CONNECTIONS) {
        return -1;
    }
    for (int i = 0; i < v->connection_count; i++) {
        if (v->connections[i].from == from &&
            v->connections[i].to == to) {
            return -1;
        }
    }
    VoidConnection* c = &v->connections[v->connection_count];
    c->from = from;
    c->to = to;
    c->weight = weight;
    v->connection_count++;
    return 0;
}

void void_fire(VoidState* v, int node_index) {
    if (!v || !void_counts_valid(v) || node_index < 0 ||
        node_index >= v->node_count) {
        return;
    }
    v->nodes[node_index].activation = 1.0f;
    v->nodes[node_index].last_fired = time(NULL);
    for (int i = 0; i < v->connection_count; i++) {
        if (v->connections[i].from == node_index) {
            int target = v->connections[i].to;
            if (target < 0 || target >= v->node_count) continue;
            float next = v->nodes[target].activation +
                         v->connections[i].weight;
            if (next > 1.0f) next = 1.0f;
            if (next < 0.0f) next = 0.0f;
            v->nodes[target].activation = next;
        }
    }
}

void void_inhibit(VoidState* v, float amount) {
    if (!v || !void_unit(amount)) return;
    v->global_inhibition = amount;
}

int void_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(VoidReportMsg)) {
        return -1;
    }
    VoidReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    VoidState* v = &void_state;
    if (!void_field(payload.label, sizeof(payload.label), 1) ||
        !void_unit_or_unreported(payload.global_inhibition) ||
        !void_unit_or_unreported(payload.excitation_threshold) ||
        !void_counts_valid(v)) {
        return -1;
    }
    int append = payload.label[0] != '\0';
    if (append) {
        if (!void_unit(payload.activation) ||
            payload.last_fired < 0 ||
            v->node_count >= MAX_VOID_NODES) {
            return -1;
        }
        for (int i = 0; i < v->node_count; i++) {
            if (strcmp(v->nodes[i].label, payload.label) == 0) {
                return -1;
            }
        }
    } else if (payload.activation != 0.0f ||
               payload.last_fired != 0) {
        return -1;
    }
    if (append) {
        VoidNode* n = &v->nodes[v->node_count];
        memset(n, 0, sizeof(*n));
        memcpy(n->label, payload.label, sizeof(n->label));
        n->activation = payload.activation;
        n->last_fired = (time_t)payload.last_fired;
        v->node_count++;
    }
    v->global_inhibition = payload.global_inhibition;
    v->excitation_threshold = payload.excitation_threshold;
    return 0;
}

VoidState* void_module_state(void) {
    return &void_state;
}

Module* void_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "void", &void_state, void_init, void_run,
                      void_cleanup);
    }
    return &m;
}
