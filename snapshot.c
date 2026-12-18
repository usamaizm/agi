#include "snapshot.h"
#include <string.h>

static SnapshotState state = {0};

void snapshot_init(void* state_ptr) {
    SnapshotState* ss = (SnapshotState*)state_ptr;
    if (!ss) return;
    memset(ss, 0, sizeof(SnapshotState));
}

void snapshot_run(void* state_ptr) {
    /* Snapshot availability is state, not evidence of a successful outcome. */
    (void)state_ptr;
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

/* SnapshotDefineMsg contract: positive id, nonempty
 * NUL-terminated zero-padded name, blob_size within the message
 * cap, zero padding past blob_size. */
static int snapshot_define_msg_valid(const SnapshotDefineMsg* payload) {
    if (payload->id <= 0) return 0;
    const char* nul = memchr(payload->name, '\0', sizeof(payload->name));
    if (!nul || nul == payload->name) return 0;
    for (const char* p = nul + 1; p < payload->name + sizeof(payload->name);
         p++) {
        if (*p != '\0') return 0;
    }
    if (payload->blob_size < 0 ||
        payload->blob_size > SNAPSHOT_MSG_BLOB_MAX) return 0;
    for (int i = payload->blob_size; i < SNAPSHOT_MSG_BLOB_MAX; i++) {
        if (payload->blob[i] != 0) return 0;
    }
    return 1;
}

int snapshot_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SnapshotDefineMsg)) {
        return -1;
    }
    SnapshotDefineMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!snapshot_define_msg_valid(&payload)) return -1;
    snapshot_define(&state, payload.id, payload.name, payload.blob,
                    payload.blob_size);
    return 0;
}
