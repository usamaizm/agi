#include "source_files.h"
#include <string.h>

static SourceFilesState state = {0};

/* Nonempty text, NUL-terminated within the field and
 * zero-padded past the NUL. */
static int source_files_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int source_files_valid(const SourceFileDescriptor* d) {
    return d &&
           source_files_field(d->path, sizeof(d->path)) &&
           source_files_field(d->module_name, sizeof(d->module_name)) &&
           d->line_count >= 0 && d->function_count >= 0 &&
           (d->modified == 0 || d->modified == 1);
}

static int source_files_count_valid(const SourceFilesState* sfs) {
    return sfs->source_file_count >= 0 &&
           sfs->source_file_count <= SOURCE_FILES_MAX;
}

static void source_files_recount(SourceFilesState* sfs) {
    sfs->modified_count = 0;
    for (int i = 0; i < sfs->source_file_count; i++) {
        if (sfs->entries[i].modified) sfs->modified_count++;
    }
}

void source_files_init(void* state_ptr) {
    SourceFilesState* sfs = (SourceFilesState*)state_ptr;
    if (sfs) memset(sfs, 0, sizeof(*sfs));
}

void source_files_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value. */
    SourceFilesState* sfs = (SourceFilesState*)state_ptr;
    if (sfs && source_files_count_valid(sfs)) source_files_recount(sfs);
}

void source_files_cleanup(void* state_ptr) {
    SourceFilesState* sfs = (SourceFilesState*)state_ptr;
    if (sfs) memset(sfs, 0, sizeof(*sfs));
}

int source_files_add(SourceFilesState* sfs, const SourceFileDescriptor* descriptor) {
    if (!sfs || !source_files_valid(descriptor) ||
        !source_files_count_valid(sfs) ||
        sfs->source_file_count >= SOURCE_FILES_MAX) {
        return -1;
    }
    for (int i = 0; i < sfs->source_file_count; i++) {
        if (strcmp(sfs->entries[i].path, descriptor->path) == 0) return -1;
    }
    sfs->entries[sfs->source_file_count] = *descriptor;
    if (descriptor->modified) sfs->modified_count++;
    return sfs->source_file_count++;
}

const SourceFileDescriptor* source_files_find(SourceFilesState* sfs, const char* path) {
    if (!sfs || !path || !source_files_count_valid(sfs)) return NULL;
    for (int i = 0; i < sfs->source_file_count; i++) {
        if (strcmp(sfs->entries[i].path, path) == 0) return &sfs->entries[i];
    }
    return NULL;
}

int source_files_count(SourceFilesState* sfs) {
    return sfs && source_files_count_valid(sfs) ? sfs->source_file_count : 0;
}

int source_files_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SourceFileReportMsg)) {
        return -1;
    }
    SourceFileReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    SourceFileDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.path, payload.path, sizeof(descriptor.path));
    memcpy(descriptor.module_name, payload.module_name,
           sizeof(descriptor.module_name));
    descriptor.line_count = payload.line_count;
    descriptor.function_count = payload.function_count;
    descriptor.modified = payload.modified;
    return source_files_add(&state, &descriptor) < 0 ? -1 : 0;
}

SourceFilesState* source_files_module_state(void) {
    return &state;
}

Module* source_files_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "source_files", &state, source_files_init, source_files_run, source_files_cleanup);
    }
    return &m;
}
