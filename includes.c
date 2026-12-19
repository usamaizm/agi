#include "includes.h"
#include <string.h>

static IncludesState state = {0};

/* Nonempty text, NUL-terminated within the field and
 * zero-padded past the NUL. */
static int includes_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int includes_valid(const IncludeDescriptor* d) {
    return d &&
           includes_field(d->source_file, sizeof(d->source_file)) &&
           includes_field(d->included_file, sizeof(d->included_file)) &&
           (d->system_include == 0 || d->system_include == 1) &&
           (d->resolved == 0 || d->resolved == 1);
}

static int includes_count_valid(const IncludesState* is) {
    return is->include_count >= 0 && is->include_count <= INCLUDES_MAX;
}

static void includes_recount(IncludesState* is) {
    is->unresolved_count = 0;
    for (int i = 0; i < is->include_count; i++) {
        if (!is->entries[i].resolved) is->unresolved_count++;
    }
}

void includes_init(void* state_ptr) {
    IncludesState* is = (IncludesState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

void includes_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value, and resolves
     * nothing. */
    IncludesState* is = (IncludesState*)state_ptr;
    if (is && includes_count_valid(is)) includes_recount(is);
}

void includes_cleanup(void* state_ptr) {
    IncludesState* is = (IncludesState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

int includes_add(IncludesState* is, const IncludeDescriptor* descriptor) {
    if (!is || !includes_valid(descriptor) ||
        !includes_count_valid(is) ||
        is->include_count >= INCLUDES_MAX) {
        return -1;
    }
    for (int i = 0; i < is->include_count; i++) {
        if (strcmp(is->entries[i].source_file, descriptor->source_file) == 0 &&
            strcmp(is->entries[i].included_file, descriptor->included_file) == 0) {
            return -1;
        }
    }
    is->entries[is->include_count] = *descriptor;
    if (!descriptor->resolved) is->unresolved_count++;
    return is->include_count++;
}

int includes_count(IncludesState* is) {
    return is && includes_count_valid(is) ? is->include_count : 0;
}

int includes_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IncludeReportMsg)) {
        return -1;
    }
    IncludeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!includes_field(payload.source_file, sizeof(payload.source_file)) ||
        !includes_field(payload.included_file, sizeof(payload.included_file))) {
        return -1;
    }
    IncludeDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.source_file, payload.source_file,
           sizeof(payload.source_file));
    memcpy(descriptor.included_file, payload.included_file,
           sizeof(payload.included_file));
    descriptor.system_include = payload.system_include;
    descriptor.resolved = payload.resolved;
    return includes_add(&state, &descriptor) < 0 ? -1 : 0;
}

IncludesState* includes_module_state(void) {
    return &state;
}

Module* includes_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "includes", &state, includes_init, includes_run, includes_cleanup);
    }
    return &m;
}
