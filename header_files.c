#include "header_files.h"
#include <string.h>

static HeaderFilesState state = {0};

/* Text NUL-terminated within the field and zero-padded
 * past the NUL; empty only when allow_empty is set. */
static int header_files_field(const char* field, size_t size,
                              int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int header_files_valid(const HeaderFileDescriptor* d) {
    return d &&
           header_files_field(d->path, sizeof(d->path), 0) &&
           header_files_field(d->guard, sizeof(d->guard), 1) &&
           d->declaration_count >= 0 && d->include_count >= 0 &&
           (d->has_guard == 0 || d->has_guard == 1) &&
           (d->has_guard == 1) == (d->guard[0] != '\0');
}

static int header_files_count_valid(const HeaderFilesState* hfs) {
    return hfs->header_file_count >= 0 &&
           hfs->header_file_count <= HEADER_FILES_MAX;
}

static void header_files_recount(HeaderFilesState* hfs) {
    hfs->missing_guard_count = 0;
    for (int i = 0; i < hfs->header_file_count; i++) {
        if (!hfs->entries[i].has_guard) hfs->missing_guard_count++;
    }
}

void header_files_init(void* state_ptr) {
    HeaderFilesState* hfs = (HeaderFilesState*)state_ptr;
    if (hfs) memset(hfs, 0, sizeof(*hfs));
}

void header_files_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value. */
    HeaderFilesState* hfs = (HeaderFilesState*)state_ptr;
    if (hfs && header_files_count_valid(hfs)) header_files_recount(hfs);
}

void header_files_cleanup(void* state_ptr) {
    HeaderFilesState* hfs = (HeaderFilesState*)state_ptr;
    if (hfs) memset(hfs, 0, sizeof(*hfs));
}

int header_files_add(HeaderFilesState* hfs, const HeaderFileDescriptor* descriptor) {
    if (!hfs || !header_files_valid(descriptor) ||
        !header_files_count_valid(hfs) ||
        hfs->header_file_count >= HEADER_FILES_MAX) {
        return -1;
    }
    for (int i = 0; i < hfs->header_file_count; i++) {
        if (strcmp(hfs->entries[i].path, descriptor->path) == 0) return -1;
    }
    hfs->entries[hfs->header_file_count] = *descriptor;
    if (!descriptor->has_guard) hfs->missing_guard_count++;
    return hfs->header_file_count++;
}

const HeaderFileDescriptor* header_files_find(HeaderFilesState* hfs, const char* path) {
    if (!hfs || !path || !header_files_count_valid(hfs)) return NULL;
    for (int i = 0; i < hfs->header_file_count; i++) {
        if (strcmp(hfs->entries[i].path, path) == 0) return &hfs->entries[i];
    }
    return NULL;
}

int header_files_count(HeaderFilesState* hfs) {
    return hfs && header_files_count_valid(hfs) ? hfs->header_file_count : 0;
}

int header_files_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HeaderFileReportMsg)) {
        return -1;
    }
    HeaderFileReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!header_files_field(payload.path, sizeof(payload.path), 0) ||
        !header_files_field(payload.guard, sizeof(payload.guard), 1)) {
        return -1;
    }
    HeaderFileDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.path, payload.path, sizeof(descriptor.path));
    memcpy(descriptor.guard, payload.guard, sizeof(payload.guard));
    descriptor.declaration_count = payload.declaration_count;
    descriptor.include_count = payload.include_count;
    descriptor.has_guard = payload.has_guard;
    return header_files_add(&state, &descriptor) < 0 ? -1 : 0;
}

HeaderFilesState* header_files_module_state(void) {
    return &state;
}

Module* header_files_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "header_files", &state, header_files_init, header_files_run, header_files_cleanup);
    }
    return &m;
}
