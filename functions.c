#include "functions.h"
#include <string.h>

static FunctionsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int functions_field(const char* field, size_t size,
                           int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int functions_valid(const FunctionDescriptor* d) {
    return d &&
           functions_field(d->name, sizeof(d->name), 0) &&
           functions_field(d->signature, sizeof(d->signature), 0) &&
           functions_field(d->module_name, sizeof(d->module_name), 0) &&
           d->parameter_count >= 0 && d->risk_level >= 0 &&
           (d->callable == 0 || d->callable == 1);
}

static int functions_count_valid(const FunctionsState* fs) {
    return fs->function_count >= 0 &&
           fs->function_count <= FUNCTIONS_MAX;
}

static void functions_recount(FunctionsState* fs) {
    fs->callable_count = 0;
    for (int i = 0; i < fs->function_count; i++) {
        if (fs->entries[i].callable) fs->callable_count++;
    }
}

void functions_init(void* state_ptr) {
    FunctionsState* fs = (FunctionsState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

void functions_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and calls nothing. */
    FunctionsState* fs = (FunctionsState*)state_ptr;
    if (fs && functions_count_valid(fs)) functions_recount(fs);
}

void functions_cleanup(void* state_ptr) {
    FunctionsState* fs = (FunctionsState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

int functions_add(FunctionsState* fs, const FunctionDescriptor* descriptor) {
    if (!fs || !functions_valid(descriptor) ||
        !functions_count_valid(fs) ||
        fs->function_count >= FUNCTIONS_MAX) {
        return -1;
    }
    for (int i = 0; i < fs->function_count; i++) {
        if (strcmp(fs->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    fs->entries[fs->function_count] = *descriptor;
    if (descriptor->callable) fs->callable_count++;
    return fs->function_count++;
}

const FunctionDescriptor* functions_find(FunctionsState* fs, const char* name) {
    if (!fs || !name || !functions_count_valid(fs)) return NULL;
    for (int i = 0; i < fs->function_count; i++) {
        if (strcmp(fs->entries[i].name, name) == 0) return &fs->entries[i];
    }
    return NULL;
}

int functions_set_callable(FunctionsState* fs, const char* name, int callable) {
    if (!fs || !name || !functions_count_valid(fs) ||
        (callable != 0 && callable != 1)) {
        return -1;
    }
    for (int i = 0; i < fs->function_count; i++) {
        if (strcmp(fs->entries[i].name, name) == 0) {
            fs->entries[i].callable = callable;
            functions_recount(fs);
            return 0;
        }
    }
    return -1;
}

int functions_count(FunctionsState* fs) {
    return fs && functions_count_valid(fs) ? fs->function_count : 0;
}

int functions_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FunctionReportMsg)) {
        return -1;
    }
    FunctionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    FunctionDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.signature, payload.signature,
           sizeof(descriptor.signature));
    memcpy(descriptor.module_name, payload.module_name,
           sizeof(descriptor.module_name));
    descriptor.parameter_count = payload.parameter_count;
    descriptor.risk_level = payload.risk_level;
    descriptor.callable = payload.callable;
    return functions_add(&state, &descriptor) < 0 ? -1 : 0;
}

FunctionsState* functions_module_state(void) {
    return &state;
}

Module* functions_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "functions", &state, functions_init, functions_run, functions_cleanup);
    }
    return &m;
}
