#include "rsi_selfmod.h"
#include "memory_safety.h"

#include <string.h>

static int valid_name(const char* name)
{
    size_t len;
    size_t i;
    if (!name) return 0;
    len = strlen(name);
    if (len == 0 || len >= RSI_SELF_MOD_NAME_MAX) return 0;
    for (i = 0; i < len; i++) {
        char c = name[i];
        int ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                 c == '_';
        if (!ok) return 0;
    }
    return 1;
}

static RsiSelfModSlot* find_slot(RsiSelfMod* self, const char* name)
{
    int i;
    for (i = 0; i < self->slot_count; i++) {
        if (strcmp(self->slots[i].name, name) == 0)
            return &self->slots[i];
    }
    return NULL;
}

static const RsiSelfModSlot* find_slot_const(const RsiSelfMod* self,
                                             const char* name)
{
    int i;
    for (i = 0; i < self->slot_count; i++) {
        if (strcmp(self->slots[i].name, name) == 0)
            return &self->slots[i];
    }
    return NULL;
}

void rsi_selfmod_init(RsiSelfMod* self)
{
    if (!self) return;
    memset(self, 0, sizeof(*self));
}

int rsi_selfmod_add_slot(RsiSelfMod* self, const char* name,
                         int64_t value, int is_protected)
{
    RsiSelfModSlot* slot;
    if (!self || !valid_name(name)) return -1;
    if (self->slot_count >= RSI_SELF_MOD_MAX_SLOTS) return -1;
    if (self->active_proposal_id != 0) return -1;
    if (find_slot(self, name)) return -1;
    slot = &self->slots[self->slot_count++];
    memset(slot, 0, sizeof(*slot));
    safe_strcpy(slot->name, name, sizeof(slot->name));
    slot->value = value;
    slot->is_protected = is_protected ? 1 : 0;
    return 0;
}

int rsi_selfmod_get(const RsiSelfMod* self, const char* name,
                    int64_t* out)
{
    const RsiSelfModSlot* slot;
    if (!self || !valid_name(name) || !out) return -1;
    slot = find_slot_const(self, name);
    if (!slot) return -1;
    *out = slot->value;
    return 0;
}

static uint64_t fnv1a(const unsigned char* data, size_t len,
                      uint64_t hash)
{
    size_t i;
    for (i = 0; i < len; i++) {
        hash ^= (uint64_t)data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int valid_changes(const RsiSelfModChange* changes,
                         int change_count)
{
    int i;
    if (!changes) return 0;
    if (change_count < 1 || change_count > RSI_SELF_MOD_MAX_CHANGES)
        return 0;
    for (i = 0; i < change_count; i++) {
        if (!valid_name(changes[i].name)) return 0;
        if (i > 0 && strcmp(changes[i - 1].name, changes[i].name) >= 0)
            return 0; /* sorted, duplicate-free */
    }
    return 1;
}

int rsi_selfmod_candidate_digest(const RsiSelfModChange* changes,
                                 int change_count,
                                 char out[RSI_SELF_MOD_DIGEST_HEX])
{
    static const char hex[] = "0123456789abcdef";
    uint64_t hash = UINT64_C(1469598103934665603);
    int i;
    int shift;
    if (!out || !valid_changes(changes, change_count)) return -1;
    for (i = 0; i < change_count; i++) {
        unsigned char sep = 0;
        uint64_t bits = (uint64_t)changes[i].new_value;
        unsigned char bytes[8];
        int b;
        hash = fnv1a((const unsigned char*)changes[i].name,
                     strlen(changes[i].name), hash);
        hash = fnv1a(&sep, 1, hash);
        for (b = 0; b < 8; b++)
            bytes[b] = (unsigned char)((bits >> (8 * b)) & 0xffu);
        hash = fnv1a(bytes, sizeof(bytes), hash);
        sep = 0xff;
        hash = fnv1a(&sep, 1, hash);
    }
    for (shift = 60; shift >= 0; shift -= 4)
        *out++ = hex[(hash >> shift) & 0xfu];
    *out = '\0';
    return 0;
}

/* Candidate must name only existing, unprotected slots and change
 * at least one value; a no-op candidate is not a modification. */
static int validate_against_image(const RsiSelfMod* self,
                                  const RsiSelfModChange* changes,
                                  int change_count)
{
    int i;
    int differs = 0;
    if (!valid_changes(changes, change_count)) return 0;
    for (i = 0; i < change_count; i++) {
        const RsiSelfModSlot* slot =
            find_slot_const(self, changes[i].name);
        if (!slot || slot->is_protected) return 0;
        if (slot->value != changes[i].new_value) differs = 1;
    }
    return differs;
}

int rsi_selfmod_propose(RsiSelfMod* self, RsiLoop* loop, int parent_id,
                        const char* target,
                        const RsiSelfModChange* changes,
                        int change_count, const RsiBar* bar)
{
    char digest[RSI_SELF_MOD_DIGEST_HEX];
    if (!self || !loop || !bar) return -1;
    if (!validate_against_image(self, changes, change_count)) {
        self->rejected_count++;
        return -1;
    }
    if (rsi_selfmod_candidate_digest(changes, change_count, digest) != 0)
        return -1;
    return rsi_loop_propose(loop, parent_id, target, digest, bar);
}

int rsi_selfmod_apply(RsiSelfMod* self, RsiLoop* loop, int proposal_id,
                      const RsiSelfModChange* changes, int change_count)
{
    char digest[RSI_SELF_MOD_DIGEST_HEX];
    const RsiProposal* proposal;
    int i;
    if (!self || !loop) return -1;
    proposal = rsi_loop_get(loop, proposal_id);
    if (!proposal || proposal->stage != RSI_STAGE_PROMOTED ||
        self->active_proposal_id != 0 ||
        !validate_against_image(self, changes, change_count) ||
        rsi_selfmod_candidate_digest(changes, change_count, digest) != 0 ||
        strcmp(digest, proposal->candidate_digest) != 0) {
        self->rejected_count++;
        return -1;
    }
    memcpy(self->snapshot, self->slots, sizeof(self->slots));
    self->snapshot_count = self->slot_count;
    for (i = 0; i < change_count; i++)
        find_slot(self, changes[i].name)->value = changes[i].new_value;
    self->active_proposal_id = proposal_id;
    self->generation++;
    self->applied_count++;
    return 0;
}

int rsi_selfmod_rollback(RsiSelfMod* self, RsiLoop* loop,
                         int proposal_id)
{
    if (!self || !loop) return -1;
    if (self->active_proposal_id == 0 ||
        self->active_proposal_id != proposal_id) {
        self->rejected_count++;
        return -1;
    }
    if (rsi_loop_rollback(loop, proposal_id) != 0) {
        self->rejected_count++;
        return -1;
    }
    memcpy(self->slots, self->snapshot, sizeof(self->slots));
    self->slot_count = self->snapshot_count;
    self->snapshot_count = 0;
    self->active_proposal_id = 0;
    self->generation++;
    self->rolled_back_count++;
    return 0;
}
