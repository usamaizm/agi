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
    /* An explicit id at or past next_id must advance it, or a later
     * auto-assigned id would collide with this entry. */
    else if (copy.id >= ss->next_id) ss->next_id = copy.id + 1;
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


/* SnapshotDefineMsg contract: positive id, nonempty
 * NUL-terminated zero-padded name, blob_size within the message
 * cap, zero padding past blob_size. */
static int snapshots_define_msg_valid(const SnapshotDefineMsg* payload) {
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

int snapshots_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SnapshotDefineMsg)) {
        return -1;
    }
    SnapshotDefineMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!snapshots_define_msg_valid(&payload)) return -1;
    if (state.snapshot_count >= SNAPSHOTS_MAX) return -1;
    if (snapshots_get(&state, payload.id) != NULL) return -1;
    SnapshotDescriptor descriptor = {0};
    descriptor.id = payload.id;
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.blob, payload.blob, (size_t)payload.blob_size);
    descriptor.blob_size = payload.blob_size;
    return snapshots_add(&state, &descriptor) < 0 ? -1 : 0;
}
