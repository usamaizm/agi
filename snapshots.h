#ifndef SNAPSHOTS_H
#define SNAPSHOTS_H

#include "snapshot.h"

#define SNAPSHOTS_MAX 256

typedef struct {
    SnapshotDescriptor entries[SNAPSHOTS_MAX];
    int snapshot_count;
    int next_id;
} SnapshotsState;

void snapshots_init(void* state);
void snapshots_run(void* state);
void snapshots_cleanup(void* state);

int snapshots_add(SnapshotsState* ss, const SnapshotDescriptor* descriptor);
const SnapshotDescriptor* snapshots_get(SnapshotsState* ss, int id);
int snapshots_count(SnapshotsState* ss);

SnapshotsState* snapshots_module_state(void);
Module* snapshots_module(void);

/* Real handler (dummy-handler tranche 2): MSG_NOTIFY with an exact
 * SnapshotDefineMsg payload (snapshot.h) appends the descriptor
 * via snapshots_add. A duplicate id or a full table is rejected
 * (-1) with state untouched, as is any other type/size or
 * malformed payload. */
int snapshots_handle_message(const Message* msg);

#endif

