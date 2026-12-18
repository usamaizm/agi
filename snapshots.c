#include "snapshots.h"
#include <string.h>

static SnapshotsState state = {0};

void snapshots_init(void* state_ptr) {
    SnapshotsState* ss = (SnapshotsState*)state_ptr;
    if (!ss) return;
    memset(ss, 0, sizeof(SnapshotsState));
    ss->next_id = 1;
}

void snapshots_run(void* state_ptr) {
    (void)state_ptr;
}

void snapshots_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int snapshots_add(SnapshotsState* ss, const SnapshotDescriptor* descriptor) {
    if (!ss || !descriptor || ss->snapshot_count >= SNAPSHOTS_MAX) return -1;
    SnapshotDescriptor copy = *descriptor;
    if (copy.id <= 0) copy.id = ss->next_id++;
    ss->entries[ss->snapshot_count] = copy;
    return ss->snapshot_count++;
}

const SnapshotDescriptor* snapshots_get(SnapshotsState* ss, int id) {
    if (!ss || id <= 0) return NULL;
    for (int i = 0; i < ss->snapshot_count; i++) {
        if (ss->entries[i].id == id) return &ss->entries[i];
    }
    return NULL;
}

int snapshots_count(SnapshotsState* ss) {
    return ss ? ss->snapshot_count : 0;
}

SnapshotsState* snapshots_module_state(void) {
    return &state;
}

Module* snapshots_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "snapshots", &state, snapshots_init, snapshots_run, snapshots_cleanup);
    }
    return &m;
}

