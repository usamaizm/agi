#include "parameters.h"
#include <string.h>

static ParametersState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int parameters_field(const char* field, size_t size,
                            int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int parameters_valid(const ParameterDescriptor* d) {
    return d &&
           parameters_field(d->name, sizeof(d->name), 0) &&
           parameters_field(d->type_name, sizeof(d->type_name), 0) &&
           d->position >= 0 &&
           (d->required == 0 || d->required == 1);
}

static int parameters_count_valid(const ParametersState* ps) {
    return ps->parameter_count >= 0 &&
           ps->parameter_count <= PARAMETERS_MAX;
}

static void parameters_recount(ParametersState* ps) {
    ps->required_count = 0;
    for (int i = 0; i < ps->parameter_count; i++) {
        if (ps->entries[i].required) ps->required_count++;
    }
}

void parameters_init(void* state_ptr) {
    ParametersState* ps = (ParametersState*)state_ptr;
    if (ps) memset(ps, 0, sizeof(*ps));
}

void parameters_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value. */
    ParametersState* ps = (ParametersState*)state_ptr;
    if (ps && parameters_count_valid(ps)) parameters_recount(ps);
}

void parameters_cleanup(void* state_ptr) {
    ParametersState* ps = (ParametersState*)state_ptr;
    if (ps) memset(ps, 0, sizeof(*ps));
}

int parameters_add(ParametersState* ps, const ParameterDescriptor* descriptor) {
    if (!ps || !parameters_valid(descriptor) ||
        !parameters_count_valid(ps) ||
        ps->parameter_count >= PARAMETERS_MAX) {
        return -1;
    }
    for (int i = 0; i < ps->parameter_count; i++) {
        if (strcmp(ps->entries[i].name, descriptor->name) == 0 ||
            ps->entries[i].position == descriptor->position) {
            return -1;
        }
    }
    ps->entries[ps->parameter_count] = *descriptor;
    if (descriptor->required) ps->required_count++;
    return ps->parameter_count++;
}

const ParameterDescriptor* parameters_find(ParametersState* ps, const char* name) {
    if (!ps || !name || !parameters_count_valid(ps)) return NULL;
    for (int i = 0; i < ps->parameter_count; i++) {
        if (strcmp(ps->entries[i].name, name) == 0) return &ps->entries[i];
    }
    return NULL;
}

int parameters_count(ParametersState* ps) {
    return ps && parameters_count_valid(ps) ? ps->parameter_count : 0;
}

int parameters_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ParameterReportMsg)) {
        return -1;
    }
    ParameterReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ParameterDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.type_name, payload.type_name,
           sizeof(descriptor.type_name));
    descriptor.position = payload.position;
    descriptor.required = payload.required;
    return parameters_add(&state, &descriptor) < 0 ? -1 : 0;
}

ParametersState* parameters_module_state(void) {
    return &state;
}

Module* parameters_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "parameters", &state, parameters_init, parameters_run, parameters_cleanup);
    }
    return &m;
}
