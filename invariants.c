#include "invariants.h"
#include <string.h>

static InvariantsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int invariants_field(const char* field, size_t size,
                            int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int invariants_valid(const InvariantDescriptor* d) {
    return d &&
           invariants_field(d->name, sizeof(d->name), 0) &&
           invariants_field(d->rule, sizeof(d->rule), 0) &&
           d->severity >= 0 &&
           (d->satisfied == 0 || d->satisfied == 1);
}

static int invariants_count_valid(const InvariantsState* is) {
    return is->invariant_count >= 0 &&
           is->invariant_count <= INVARIANTS_MAX;
}

static void invariants_recount(InvariantsState* is) {
    is->broken_count = 0;
    for (int i = 0; i < is->invariant_count; i++) {
        if (!is->entries[i].satisfied) is->broken_count++;
    }
}

void invariants_init(void* state_ptr) {
    InvariantsState* is = (InvariantsState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

void invariants_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and satisfies
     * nothing. */
    InvariantsState* is = (InvariantsState*)state_ptr;
    if (is && invariants_count_valid(is)) invariants_recount(is);
}

void invariants_cleanup(void* state_ptr) {
    InvariantsState* is = (InvariantsState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

int invariants_add(InvariantsState* is, const InvariantDescriptor* descriptor) {
    if (!is || !invariants_valid(descriptor) ||
        !invariants_count_valid(is) ||
        is->invariant_count >= INVARIANTS_MAX) {
        return -1;
    }
    for (int i = 0; i < is->invariant_count; i++) {
        if (strcmp(is->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    is->entries[is->invariant_count] = *descriptor;
    if (!descriptor->satisfied) is->broken_count++;
    return is->invariant_count++;
}

int invariants_set_satisfied(InvariantsState* is, const char* name, int satisfied) {
    if (!is || !name || !invariants_count_valid(is) ||
        (satisfied != 0 && satisfied != 1)) {
        return -1;
    }
    for (int i = 0; i < is->invariant_count; i++) {
        if (strcmp(is->entries[i].name, name) == 0) {
            if (is->entries[i].satisfied != satisfied) {
                is->entries[i].satisfied = satisfied;
                is->broken_count += satisfied ? -1 : 1;
            }
            return 0;
        }
    }
    return -1;
}

int invariants_count(InvariantsState* is) {
    return is && invariants_count_valid(is) ? is->invariant_count : 0;
}

int invariants_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(InvariantReportMsg)) {
        return -1;
    }
    InvariantReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    InvariantDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.rule, payload.rule, sizeof(descriptor.rule));
    descriptor.severity = payload.severity;
    descriptor.satisfied = payload.satisfied;
    return invariants_add(&state, &descriptor) < 0 ? -1 : 0;
}

InvariantsState* invariants_module_state(void) {
    return &state;
}

Module* invariants_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "invariants", &state, invariants_init, invariants_run, invariants_cleanup);
    }
    return &m;
}
