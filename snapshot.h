#ifndef SNAPSHOT_H
#define SNAPSHOT_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define SNAPSHOT_NAME_MAX 64
#define SNAPSHOT_BLOB_MAX 256

typedef struct {
    int id;
    char name[SNAPSHOT_NAME_MAX];
    unsigned char blob[SNAPSHOT_BLOB_MAX];
    int blob_size;
} SnapshotDescriptor;

typedef struct {
    SnapshotDescriptor current;
    int initialized;
} SnapshotState;

void snapshot_init(void* state);
void snapshot_run(void* state);
void snapshot_cleanup(void* state);

void snapshot_define(SnapshotState* ss, int id, const char* name, const unsigned char* blob, int blob_size);
const SnapshotDescriptor* snapshot_descriptor(SnapshotState* ss);

SnapshotState* snapshot_module_state(void);
Module* snapshot_module(void);

/* Binary MSG_NOTIFY payload shared by the snapshot and snapshots
 * handlers. The name is NUL-terminated and zero-padded; blob_size
 * is 0..SNAPSHOT_MSG_BLOB_MAX (a message cannot carry the full
 * SNAPSHOT_BLOB_MAX descriptor blob) and blob bytes past
 * blob_size are zero. id must be > 0. */
#define SNAPSHOT_MSG_BLOB_MAX 128
typedef struct {
    int32_t id;
    char name[SNAPSHOT_NAME_MAX];
    unsigned char blob[SNAPSHOT_MSG_BLOB_MAX];
    int32_t blob_size;
} SnapshotDefineMsg;

/* Real handler (dummy-handler tranche 2): MSG_NOTIFY with an exact
 * SnapshotDefineMsg payload defines the current descriptor via
 * snapshot_define (replacing any previous one, per module
 * semantics). Any other type/size or malformed payload is
 * rejected (-1) with state untouched. */
int snapshot_handle_message(const Message* msg);

#endif

