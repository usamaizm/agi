#ifndef SNAPSHOT_H
#define SNAPSHOT_H

#include "module.h"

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

#endif

