#include "header_files.h"
#include <string.h>

static HeaderFilesState state = {0};

void header_files_init(void* state_ptr) {
    HeaderFilesState* hfs = (HeaderFilesState*)state_ptr;
    if (!hfs) return;
    memset(hfs, 0, sizeof(HeaderFilesState));
}

void header_files_run(void* state_ptr) {
    HeaderFilesState* hfs = (HeaderFilesState*)state_ptr;
    if (!hfs) return;
    hfs->missing_guard_count = 0;
    for (int i = 0; i < hfs->header_file_count; i++) {
        if (!hfs->entries[i].has_guard) hfs->missing_guard_count++;
    }
}

void header_files_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int header_files_add(HeaderFilesState* hfs, const HeaderFileDescriptor* descriptor) {
    if (!hfs || !descriptor || hfs->header_file_count >= HEADER_FILES_MAX) return -1;
    for (int i = 0; i < hfs->header_file_count; i++) {
        if (strcmp(hfs->entries[i].path, descriptor->path) == 0) {
            hfs->entries[i] = *descriptor;
            return i;
        }
    }
    hfs->entries[hfs->header_file_count] = *descriptor;
    return hfs->header_file_count++;
}

const HeaderFileDescriptor* header_files_find(HeaderFilesState* hfs, const char* path) {
    if (!hfs || !path) return NULL;
    for (int i = 0; i < hfs->header_file_count; i++) {
        if (strcmp(hfs->entries[i].path, path) == 0) return &hfs->entries[i];
    }
    return NULL;
}

int header_files_count(HeaderFilesState* hfs) {
    return hfs ? hfs->header_file_count : 0;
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
