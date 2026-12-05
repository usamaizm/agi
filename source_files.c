#include "source_files.h"
#include <string.h>

static SourceFilesState state = {0};

void source_files_init(void* state_ptr) {
    SourceFilesState* sfs = (SourceFilesState*)state_ptr;
    if (!sfs) return;
    memset(sfs, 0, sizeof(SourceFilesState));
}

void source_files_run(void* state_ptr) {
    SourceFilesState* sfs = (SourceFilesState*)state_ptr;
    if (!sfs) return;
    sfs->modified_count = 0;
    for (int i = 0; i < sfs->source_file_count; i++) {
        if (sfs->entries[i].modified) sfs->modified_count++;
    }
}

void source_files_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int source_files_add(SourceFilesState* sfs, const SourceFileDescriptor* descriptor) {
    if (!sfs || !descriptor || sfs->source_file_count >= SOURCE_FILES_MAX) return -1;
    for (int i = 0; i < sfs->source_file_count; i++) {
        if (strcmp(sfs->entries[i].path, descriptor->path) == 0) {
            sfs->entries[i] = *descriptor;
            return i;
        }
    }
    sfs->entries[sfs->source_file_count] = *descriptor;
    return sfs->source_file_count++;
}

const SourceFileDescriptor* source_files_find(SourceFilesState* sfs, const char* path) {
    if (!sfs || !path) return NULL;
    for (int i = 0; i < sfs->source_file_count; i++) {
        if (strcmp(sfs->entries[i].path, path) == 0) return &sfs->entries[i];
    }
    return NULL;
}

int source_files_count(SourceFilesState* sfs) {
    return sfs ? sfs->source_file_count : 0;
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
