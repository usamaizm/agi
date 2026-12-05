#include "snapshot.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static SnapshotState state = {0};

void snapshot_init(void* state_ptr) {
    SnapshotState* ss = (SnapshotState*)state_ptr;
    if (!ss) return;
    memset(ss, 0, sizeof(SnapshotState));
}

void snapshot_run(void* state_ptr) {
    SnapshotState* ss = (SnapshotState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ss || !ctx) return;
    if (ss->initialized && rand() % 100 < 5) {
        emit_action(ctx, ACTION_REWARD, 0.02f, 0);
    }
}

void snapshot_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void snapshot_define(SnapshotState* ss, int id, const char* name, const unsigned char* blob, int blob_size) {
    if (!ss || !name) return;
    ss->current.id = id;
    strncpy(ss->current.name, name, sizeof(ss->current.name) - 1);
    ss->current.name[sizeof(ss->current.name) - 1] = '\0';
    if (blob && blob_size > 0) {
        if (blob_size > SNAPSHOT_BLOB_MAX) blob_size = SNAPSHOT_BLOB_MAX;
        memcpy(ss->current.blob, blob, (size_t)blob_size);
        ss->current.blob_size = blob_size;
    } else {
        ss->current.blob_size = 0;
    }
    ss->initialized = 1;
}

const SnapshotDescriptor* snapshot_descriptor(SnapshotState* ss) {
    if (!ss || !ss->initialized) return NULL;
    return &ss->current;
}

SnapshotState* snapshot_module_state(void) {
    return &state;
}

Module* snapshot_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "snapshot", &state, snapshot_init, snapshot_run, snapshot_cleanup);
    }
    return &m;
}

