#include "patches.h"
#include <limits.h>
#include <string.h>

static PatchesState state = {0};

static int patches_field(const char* field, size_t size,
                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int patches_valid(const PatchDescriptor* d) {
    /* INT_MAX rejects so next_id can stay ahead of every
     * recorded id without wrapping. */
    return d && d->id > 0 && d->id < INT_MAX &&
           patches_field(d->target_file, sizeof(d->target_file), 0) &&
           patches_field(d->summary, sizeof(d->summary), 1) &&
           ((d->line_start == 0 && d->line_end == 0) ||
            (d->line_start >= 1 && d->line_end >= d->line_start)) &&
           (d->applied == 0 || d->applied == 1);
}

static int patches_count_valid(const PatchesState* ps) {
    return ps->patch_count >= 0 &&
           ps->patch_count <= PATCHES_MAX;
}

static void patches_recount(PatchesState* ps) {
    ps->applied_count = 0;
    for (int i = 0; i < ps->patch_count; i++) {
        if (ps->entries[i].applied) ps->applied_count++;
    }
}

void patches_init(void* state_ptr) {
    PatchesState* ps = (PatchesState*)state_ptr;
    if (ps) {
        memset(ps, 0, sizeof(*ps));
        ps->next_id = 1;
    }
}

void patches_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and applies
     * nothing. */
    PatchesState* ps = (PatchesState*)state_ptr;
    if (ps && patches_count_valid(ps)) patches_recount(ps);
}

void patches_cleanup(void* state_ptr) {
    PatchesState* ps = (PatchesState*)state_ptr;
    if (ps) memset(ps, 0, sizeof(*ps));
}

int patches_add(PatchesState* ps, const PatchDescriptor* descriptor) {
    if (!ps || !patches_valid(descriptor) ||
        !patches_count_valid(ps) ||
        ps->patch_count >= PATCHES_MAX) {
        return -1;
    }
    for (int i = 0; i < ps->patch_count; i++) {
        if (ps->entries[i].id == descriptor->id) return -1;
    }
    ps->entries[ps->patch_count] = *descriptor;
    if (descriptor->id >= ps->next_id) {
        ps->next_id = descriptor->id + 1;
    }
    ps->patch_count++;
    patches_recount(ps);
    return ps->patch_count - 1;
}

int patches_set_applied(PatchesState* ps, int id, int applied) {
    if (!ps || id <= 0 || !patches_count_valid(ps) ||
        (applied != 0 && applied != 1)) {
        return -1;
    }
    for (int i = 0; i < ps->patch_count; i++) {
        if (ps->entries[i].id == id) {
            ps->entries[i].applied = applied;
            patches_recount(ps);
            return 0;
        }
    }
    return -1;
}

int patches_count(PatchesState* ps) {
    return ps && patches_count_valid(ps) ? ps->patch_count : 0;
}

int patches_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PatchReportMsg)) {
        return -1;
    }
    PatchReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    PatchDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.id = payload.id;
    memcpy(descriptor.target_file, payload.target_file,
           sizeof(payload.target_file));
    memcpy(descriptor.summary, payload.summary,
           sizeof(payload.summary));
    descriptor.line_start = payload.line_start;
    descriptor.line_end = payload.line_end;
    descriptor.applied = payload.applied;
    return patches_add(&state, &descriptor) < 0 ? -1 : 0;
}

PatchesState* patches_module_state(void) {
    return &state;
}

Module* patches_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "patches", &state, patches_init, patches_run, patches_cleanup);
    }
    return &m;
}
