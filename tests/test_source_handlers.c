/* Dummy-handler tranche 18: source-cluster handler contracts.
 * Accept records exactly; unknown types and malformed payloads
 * reject (-1) with state untouched; nothing fabricates a path,
 * count, guard, or resolution. */
#include "source_file.h"
#include "source_files.h"
#include "header_file.h"
#include "header_files.h"
#include "include.h"
#include "includes.h"
#include "port.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static SourceFileReportMsg good_source(void) {
    SourceFileReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.path, "cognition.c");
    strcpy(m.module_name, "cognition");
    m.line_count = 1200;
    m.function_count = 40;
    m.modified = 1;
    return m;
}

static HeaderFileReportMsg good_header(void) {
    HeaderFileReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.path, "cognition.h");
    strcpy(m.guard, "COGNITION_H");
    m.declaration_count = 25;
    m.include_count = 3;
    m.has_guard = 1;
    return m;
}

static IncludeReportMsg good_include(void) {
    IncludeReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.source_file, "cognition.c");
    strcpy(m.included_file, "cognition.h");
    m.system_include = 0;
    m.resolved = 1;
    return m;
}

static void test_source_file(void) {
    source_file_init(source_file_module_state());
    SourceFileState* sf = source_file_module_state();
    assert(!sf->initialized && source_file_descriptor(sf) == NULL);

    SourceFileReportMsg good = good_source();
    Message msg = notify(&good, sizeof(good));
    assert(source_file_handle_message(&msg) == 0);
    const SourceFileDescriptor* d = source_file_descriptor(sf);
    assert(d && strcmp(d->path, "cognition.c") == 0);
    assert(strcmp(d->module_name, "cognition") == 0);
    assert(d->line_count == 1200 && d->function_count == 40);
    assert(d->modified == 1);

    SourceFileReportMsg bad = good;
    bad.line_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(source_file_handle_message(&msg) == -1);
    bad = good; bad.function_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(source_file_handle_message(&msg) == -1);
    bad = good; bad.modified = 2;
    msg = notify(&bad, sizeof(bad));
    assert(source_file_handle_message(&msg) == -1);
    bad = good; bad.path[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(source_file_handle_message(&msg) == -1);
    bad = good; bad.module_name[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(source_file_handle_message(&msg) == -1);
    bad = good; bad.path[20] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(source_file_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(source_file_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(source_file_handle_message(&msg) == -1);
    assert(source_file_handle_message(NULL) == -1);
    assert(sf->current.line_count == 1200 && sf->current.modified == 1);

    /* Explicit define is exact; stale counts never carry over,
     * and over-long names reject instead of truncating. */
    source_file_define(sf, "memory.c", "memory");
    assert(strcmp(sf->current.path, "memory.c") == 0);
    assert(sf->current.line_count == 0 && sf->current.modified == 0);
    char long_path[SOURCE_FILE_PATH_MAX + 8];
    memset(long_path, 'a', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = '\0';
    source_file_define(sf, long_path, "memory");
    assert(strcmp(sf->current.path, "memory.c") == 0);
    source_file_define(sf, "", "memory");
    assert(strcmp(sf->current.path, "memory.c") == 0);
    source_file_set_counts(sf, 10, 2);
    assert(sf->current.line_count == 10);
    source_file_set_counts(sf, -1, 2);
    assert(sf->current.line_count == 10);
    source_file_set_modified(sf, 1);
    assert(sf->current.modified == 1);
    source_file_set_modified(sf, 7);
    assert(sf->current.modified == 1);
    source_file_init(NULL);
    source_file_run(NULL);
    source_file_cleanup(NULL);
    for (int i = 0; i < 200; i++) source_file_run(sf);
    assert(sf->current.line_count == 10 && sf->current.modified == 1);
}

static void test_source_files(void) {
    source_files_init(source_files_module_state());
    SourceFilesState* sfs = source_files_module_state();
    assert(source_files_count(sfs) == 0 && sfs->modified_count == 0);

    SourceFileReportMsg good = good_source();
    Message msg = notify(&good, sizeof(good));
    assert(source_files_handle_message(&msg) == 0);
    assert(source_files_count(sfs) == 1);
    /* Derived count is exact on append, not only after a tick. */
    assert(sfs->modified_count == 1);
    const SourceFileDescriptor* d = source_files_find(sfs, "cognition.c");
    assert(d && d->line_count == 1200 && d->modified == 1);
    assert(source_files_find(sfs, "missing.c") == NULL);

    /* Duplicate path rejects instead of silently replacing. */
    SourceFileReportMsg dup = good;
    dup.line_count = 5;
    msg = notify(&dup, sizeof(dup));
    assert(source_files_handle_message(&msg) == -1);
    assert(source_files_count(sfs) == 1);
    assert(source_files_find(sfs, "cognition.c")->line_count == 1200);

    SourceFileReportMsg bad = good;
    strcpy(bad.path, "other.c");
    bad.modified = -1;
    msg = notify(&bad, sizeof(bad));
    assert(source_files_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(source_files_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(source_files_handle_message(&msg) == -1);
    assert(source_files_handle_message(NULL) == -1);
    assert(source_files_count(sfs) == 1 && sfs->modified_count == 1);

    /* Explicit add validates exactly. */
    SourceFileDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.path, "memory.c");
    strcpy(desc.module_name, "memory");
    desc.line_count = 300;
    assert(source_files_add(sfs, &desc) == 1);
    assert(sfs->modified_count == 1);
    assert(source_files_add(sfs, &desc) == -1); /* duplicate */
    desc.line_count = -1;
    strcpy(desc.path, "x.c");
    assert(source_files_add(sfs, &desc) == -1);
    assert(source_files_add(sfs, NULL) == -1);
    assert(source_files_add(NULL, &desc) == -1);
    assert(source_files_count(sfs) == 2);

    /* A full table rejects. */
    sfs->source_file_count = SOURCE_FILES_MAX;
    SourceFileReportMsg full = good;
    strcpy(full.path, "full.c");
    msg = notify(&full, sizeof(full));
    assert(source_files_handle_message(&msg) == -1);
    sfs->source_file_count = 2;
    for (int i = 0; i < 200; i++) source_files_run(sfs);
    assert(source_files_count(sfs) == 2 && sfs->modified_count == 1);
    source_files_init(NULL);
    source_files_run(NULL);
    source_files_cleanup(NULL);
}

static void test_header_file(void) {
    header_file_init(header_file_module_state());
    HeaderFileState* hf = header_file_module_state();
    assert(!hf->initialized && header_file_descriptor(hf) == NULL);

    HeaderFileReportMsg good = good_header();
    Message msg = notify(&good, sizeof(good));
    assert(header_file_handle_message(&msg) == 0);
    const HeaderFileDescriptor* d = header_file_descriptor(hf);
    assert(d && strcmp(d->path, "cognition.h") == 0);
    assert(strcmp(d->guard, "COGNITION_H") == 0 && d->has_guard == 1);
    assert(d->declaration_count == 25 && d->include_count == 3);

    /* Guard presence must be consistent with the guard text. */
    HeaderFileReportMsg bad = good;
    bad.has_guard = 0;
    msg = notify(&bad, sizeof(bad));
    assert(header_file_handle_message(&msg) == -1);
    bad = good; bad.guard[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(header_file_handle_message(&msg) == -1);
    bad = good; bad.declaration_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(header_file_handle_message(&msg) == -1);
    bad = good; bad.include_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(header_file_handle_message(&msg) == -1);
    bad = good; bad.path[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(header_file_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(header_file_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(header_file_handle_message(&msg) == -1);
    assert(header_file_handle_message(NULL) == -1);
    assert(hf->current.declaration_count == 25 && hf->current.has_guard == 1);

    /* Explicit define: no guard is recorded as no guard, and
     * stale counts/guard never carry over. */
    header_file_define(hf, "memory.h", NULL);
    assert(strcmp(hf->current.path, "memory.h") == 0);
    assert(hf->current.has_guard == 0 && hf->current.guard[0] == '\0');
    assert(hf->current.declaration_count == 0);
    header_file_define(hf, "memory.h", "");
    assert(hf->current.has_guard == 0);
    char long_guard[HEADER_GUARD_MAX + 8];
    memset(long_guard, 'G', sizeof(long_guard) - 1);
    long_guard[sizeof(long_guard) - 1] = '\0';
    header_file_define(hf, "other.h", long_guard);
    assert(strcmp(hf->current.path, "memory.h") == 0);
    header_file_set_counts(hf, 9, 1);
    assert(hf->current.declaration_count == 9);
    header_file_set_counts(hf, -1, 1);
    assert(hf->current.declaration_count == 9);
    header_file_init(NULL);
    header_file_run(NULL);
    header_file_cleanup(NULL);
    for (int i = 0; i < 200; i++) header_file_run(hf);
    assert(hf->current.declaration_count == 9 && hf->current.has_guard == 0);
}

static void test_header_files(void) {
    header_files_init(header_files_module_state());
    HeaderFilesState* hfs = header_files_module_state();
    assert(header_files_count(hfs) == 0 && hfs->missing_guard_count == 0);

    HeaderFileReportMsg good = good_header();
    Message msg = notify(&good, sizeof(good));
    assert(header_files_handle_message(&msg) == 0);
    assert(header_files_count(hfs) == 1 && hfs->missing_guard_count == 0);

    HeaderFileReportMsg unguarded;
    memset(&unguarded, 0, sizeof(unguarded));
    strcpy(unguarded.path, "legacy.h");
    unguarded.declaration_count = 4;
    msg = notify(&unguarded, sizeof(unguarded));
    assert(header_files_handle_message(&msg) == 0);
    /* Derived count is exact on append, not only after a tick. */
    assert(header_files_count(hfs) == 2 && hfs->missing_guard_count == 1);
    assert(header_files_find(hfs, "legacy.h") != NULL);
    assert(header_files_find(hfs, "missing.h") == NULL);

    /* Duplicate path rejects instead of silently replacing. */
    HeaderFileReportMsg dup = good;
    dup.declaration_count = 1;
    msg = notify(&dup, sizeof(dup));
    assert(header_files_handle_message(&msg) == -1);
    assert(header_files_find(hfs, "cognition.h")->declaration_count == 25);

    HeaderFileReportMsg bad = good;
    strcpy(bad.path, "other.h");
    bad.has_guard = 0; /* inconsistent with guard text */
    msg = notify(&bad, sizeof(bad));
    assert(header_files_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(header_files_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(header_files_handle_message(&msg) == -1);
    assert(header_files_handle_message(NULL) == -1);
    assert(header_files_count(hfs) == 2 && hfs->missing_guard_count == 1);

    hfs->header_file_count = HEADER_FILES_MAX;
    HeaderFileReportMsg full = good;
    strcpy(full.path, "full.h");
    msg = notify(&full, sizeof(full));
    assert(header_files_handle_message(&msg) == -1);
    hfs->header_file_count = 2;
    for (int i = 0; i < 200; i++) header_files_run(hfs);
    assert(header_files_count(hfs) == 2 && hfs->missing_guard_count == 1);
    header_files_init(NULL);
    header_files_run(NULL);
    header_files_cleanup(NULL);
}

static void test_include(void) {
    include_init(include_module_state());
    IncludeState* is = include_module_state();
    assert(!is->initialized && include_descriptor(is) == NULL);

    IncludeReportMsg good = good_include();
    Message msg = notify(&good, sizeof(good));
    assert(include_handle_message(&msg) == 0);
    const IncludeDescriptor* d = include_descriptor(is);
    assert(d && strcmp(d->source_file, "cognition.c") == 0);
    assert(strcmp(d->included_file, "cognition.h") == 0);
    assert(d->system_include == 0 && d->resolved == 1);

    IncludeReportMsg bad = good;
    bad.system_include = 2;
    msg = notify(&bad, sizeof(bad));
    assert(include_handle_message(&msg) == -1);
    bad = good; bad.resolved = -1;
    msg = notify(&bad, sizeof(bad));
    assert(include_handle_message(&msg) == -1);
    bad = good; bad.included_file[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(include_handle_message(&msg) == -1);
    bad = good; bad.source_file[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(include_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(include_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(include_handle_message(&msg) == -1);
    assert(include_handle_message(NULL) == -1);
    assert(is->current.resolved == 1);

    /* Explicit define resets resolved; flags are never coerced. */
    include_define(is, "memory.c", "stdio.h", 1);
    assert(strcmp(is->current.included_file, "stdio.h") == 0);
    assert(is->current.system_include == 1 && is->current.resolved == 0);
    include_define(is, "memory.c", "stdio.h", 7);
    assert(is->current.system_include == 1);
    include_set_resolved(is, 1);
    assert(is->current.resolved == 1);
    include_set_resolved(is, 3);
    assert(is->current.resolved == 1);
    include_init(NULL);
    include_run(NULL);
    include_cleanup(NULL);
    for (int i = 0; i < 200; i++) include_run(is);
    assert(is->current.resolved == 1);
}

static void test_includes(void) {
    includes_init(includes_module_state());
    IncludesState* is = includes_module_state();
    assert(includes_count(is) == 0 && is->unresolved_count == 0);

    IncludeReportMsg good = good_include();
    Message msg = notify(&good, sizeof(good));
    assert(includes_handle_message(&msg) == 0);
    assert(includes_count(is) == 1 && is->unresolved_count == 0);

    IncludeReportMsg unresolved;
    memset(&unresolved, 0, sizeof(unresolved));
    strcpy(unresolved.source_file, "memory.c");
    strcpy(unresolved.included_file, "missing.h");
    msg = notify(&unresolved, sizeof(unresolved));
    assert(includes_handle_message(&msg) == 0);
    /* Derived count is exact on append; ticking resolves nothing. */
    assert(includes_count(is) == 2 && is->unresolved_count == 1);

    /* Duplicate pair rejects. */
    msg = notify(&good, sizeof(good));
    assert(includes_handle_message(&msg) == -1);
    assert(includes_count(is) == 2);

    IncludeReportMsg bad = good;
    strcpy(bad.included_file, "other.h");
    bad.resolved = 2;
    msg = notify(&bad, sizeof(bad));
    assert(includes_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(includes_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(includes_handle_message(&msg) == -1);
    assert(includes_handle_message(NULL) == -1);
    assert(includes_count(is) == 2 && is->unresolved_count == 1);

    is->include_count = INCLUDES_MAX;
    IncludeReportMsg full = good;
    strcpy(full.included_file, "full.h");
    msg = notify(&full, sizeof(full));
    assert(includes_handle_message(&msg) == -1);
    is->include_count = 2;
    for (int i = 0; i < 200; i++) includes_run(is);
    assert(includes_count(is) == 2 && is->unresolved_count == 1);
    assert(is->entries[1].resolved == 0);
    includes_init(NULL);
    includes_run(NULL);
    includes_cleanup(NULL);
}

int main(void) {
    test_source_file();
    test_source_files();
    test_header_file();
    test_header_files();
    test_include();
    test_includes();
    printf("source handler tests passed\n");
    return 0;
}
