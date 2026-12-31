#include "lane_ledger.h"

#include <string.h>

static int is_upper(char c) { return c >= 'A' && c <= 'Z'; }

static int parse_id(const char *id, int *tier_out, int *letters_out)
{
    size_t len;
    size_t i;

    if (!id)
        return -1;
    len = strlen(id);
    if (len == 2 && is_upper(id[0]) && id[1] == '1') {
        if (tier_out)
            *tier_out = 1;
        if (letters_out)
            *letters_out = 1;
        return 0;
    }
    if (len < 2 || len > LANE_LEDGER_MAX_ID)
        return -1;
    for (i = 0; i < len; i++) {
        if (!is_upper(id[i]))
            return -1;
    }
    if (tier_out)
        *tier_out = (int)len;
    if (letters_out)
        *letters_out = (int)len;
    return 0;
}

int lane_id_valid(const char *id)
{
    return parse_id(id, NULL, NULL) == 0;
}

int lane_id_tier(const char *id, int *tier_out)
{
    if (!tier_out)
        return -1;
    return parse_id(id, tier_out, NULL);
}

int lane_id_compare(const char *a, const char *b, int *cmp_out)
{
    int tier_a = 0;
    int tier_b = 0;
    int letters_a = 0;
    int letters_b = 0;
    int i;

    if (!cmp_out)
        return -1;
    if (parse_id(a, &tier_a, &letters_a) != 0 ||
        parse_id(b, &tier_b, &letters_b) != 0)
        return -1;
    if (tier_a != tier_b) {
        *cmp_out = tier_a < tier_b ? -1 : 1;
        return 0;
    }
    for (i = 0; i < letters_a; i++) {
        if (a[i] != b[i]) {
            *cmp_out = a[i] < b[i] ? -1 : 1;
            return 0;
        }
    }
    *cmp_out = 0;
    return 0;
}

int lane_id_successor(const char *id, char *out, size_t out_size)
{
    int tier = 0;
    int letters = 0;
    char buf[LANE_LEDGER_ID_BUF];
    int i;

    if (!out || out_size == 0)
        return -1;
    if (parse_id(id, &tier, &letters) != 0)
        return -1;
    if (tier == 1) {
        if (id[0] == 'Z') {
            memcpy(buf, "AA", 3);
        } else {
            buf[0] = (char)(id[0] + 1);
            buf[1] = '1';
            buf[2] = '\0';
        }
    } else {
        memcpy(buf, id, (size_t)letters + 1);
        for (i = letters - 1; i >= 0; i--) {
            if (buf[i] != 'Z') {
                buf[i] = (char)(buf[i] + 1);
                break;
            }
            buf[i] = 'A';
            if (i == 0) {
                /* Carry past the most significant letter: the next
                 * tier starts at all-A. Fail closed at the width
                 * bound instead of wrapping to a used ID. */
                if (letters >= LANE_LEDGER_MAX_ID)
                    return -1;
                memset(buf, 'A', (size_t)letters + 1);
                buf[letters + 1] = '\0';
            }
        }
    }
    if (strlen(buf) + 1 > out_size)
        return -1;
    memcpy(out, buf, strlen(buf) + 1);
    return 0;
}

int lane_tier_size(int tier, uint64_t *size_out)
{
    uint64_t size = 1;
    int i;

    if (!size_out || tier < 1 || tier > LANE_LEDGER_MAX_ID)
        return -1;
    for (i = 0; i < tier; i++) {
        if (size > UINT64_MAX / 26u)
            return -1;
        size *= 26u;
    }
    *size_out = size;
    return 0;
}

int lane_id_index(const char *id, uint64_t *index_out)
{
    int tier = 0;
    int letters = 0;
    uint64_t index = 0;
    int i;

    if (!index_out)
        return -1;
    if (parse_id(id, &tier, &letters) != 0)
        return -1;
    for (i = 0; i < letters; i++)
        index = index * 26u + (uint64_t)(id[i] - 'A');
    *index_out = index;
    return 0;
}

void lane_ledger_init(LaneLedger *ledger)
{
    if (ledger)
        memset(ledger, 0, sizeof(*ledger));
}

static int copy_bounded(char *dst, size_t dst_size, const char *src)
{
    size_t len = strlen(src);
    if (len + 1 > dst_size)
        return -1;
    memcpy(dst, src, len + 1);
    return 0;
}

static int find_index(const LaneLedger *ledger, const char *id)
{
    size_t i;
    for (i = 0; i < ledger->lane_count; i++) {
        if (strcmp(ledger->lanes[i].id, id) == 0)
            return (int)i;
    }
    return -1;
}

static int status_valid(LaneStatus status)
{
    return status >= LANE_MISSING && status < LANE_STATUS_COUNT;
}

int lane_ledger_register(LaneLedger *ledger, const char *id,
                         const char *topic, LaneStatus initial,
                         const char *evidence)
{
    LaneEntry *entry;

    if (!ledger || !topic || topic[0] == '\0')
        return -1;
    if (!lane_id_valid(id) || !status_valid(initial))
        return -1;
    if (initial == LANE_DONE)
        return -1; /* done is reached through STAGED, never declared */
    if (initial == LANE_STAGED && (!evidence || evidence[0] == '\0'))
        return -1;
    if (ledger->lane_count >= LANE_LEDGER_MAX_LANES)
        return -1;
    if (ledger->history_count >= LANE_LEDGER_MAX_HISTORY)
        return -1;
    if (find_index(ledger, id) >= 0)
        return -1;
    entry = &ledger->lanes[ledger->lane_count];
    memset(entry, 0, sizeof(*entry));
    if (copy_bounded(entry->id, sizeof(entry->id), id) != 0 ||
        copy_bounded(entry->topic, sizeof(entry->topic), topic) != 0 ||
        copy_bounded(entry->evidence, sizeof(entry->evidence),
                     evidence ? evidence : "") != 0)
        return -1;
    entry->status = initial;
    ledger->lane_count++;
    /* Registration is the first history entry: from == to records
     * the initial status without inventing a prior state. */
    {
        LaneHistoryEntry *h = &ledger->history[ledger->history_count];
        memset(h, 0, sizeof(*h));
        h->seq = (long)ledger->history_count + 1;
        copy_bounded(h->id, sizeof(h->id), id);
        h->from_status = initial;
        h->to_status = initial;
        h->owner_ruling_recorded = 0;
        ledger->history_count++;
    }
    return 0;
}

static int transition_allowed(LaneStatus from, LaneStatus to)
{
    if (from == to)
        return 0;
    switch (from) {
    case LANE_MISSING:
        return to == LANE_RUNNING || to == LANE_BLOCKED_OWNER;
    case LANE_PARTIAL:
        return to == LANE_RUNNING || to == LANE_STAGED ||
               to == LANE_BLOCKED_OWNER;
    case LANE_RUNNING:
        return to == LANE_STAGED || to == LANE_PARTIAL ||
               to == LANE_BLOCKED_OWNER || to == LANE_MISSING;
    case LANE_STAGED:
        return to == LANE_DONE || to == LANE_RUNNING;
    case LANE_BLOCKED_OWNER:
        return to == LANE_RUNNING;
    case LANE_DONE:
    case LANE_STATUS_COUNT:
        return 0;
    }
    return 0;
}

int lane_ledger_transition(LaneLedger *ledger, const char *id,
                           LaneStatus to, const char *evidence,
                           int owner_ruling_recorded)
{
    int idx;
    LaneEntry *entry;
    LaneHistoryEntry *h;

    if (!ledger || !lane_id_valid(id) || !status_valid(to))
        return -1;
    idx = find_index(ledger, id);
    if (idx < 0)
        return -1;
    entry = &ledger->lanes[idx];
    if (!transition_allowed(entry->status, to))
        return -1;
    if (entry->status == LANE_BLOCKED_OWNER && !owner_ruling_recorded)
        return -1;
    if ((to == LANE_STAGED || to == LANE_DONE) &&
        (!evidence || evidence[0] == '\0') && entry->evidence[0] == '\0')
        return -1;
    if (evidence && evidence[0] != '\0' &&
        strlen(evidence) + 1 > sizeof(entry->evidence))
        return -1;
    if (ledger->history_count >= LANE_LEDGER_MAX_HISTORY)
        return -1;
    h = &ledger->history[ledger->history_count];
    memset(h, 0, sizeof(*h));
    h->seq = (long)ledger->history_count + 1;
    copy_bounded(h->id, sizeof(h->id), id);
    h->from_status = entry->status;
    h->to_status = to;
    h->owner_ruling_recorded = owner_ruling_recorded ? 1 : 0;
    ledger->history_count++;
    if (evidence && evidence[0] != '\0')
        copy_bounded(entry->evidence, sizeof(entry->evidence), evidence);
    entry->status = to;
    return 0;
}

int lane_ledger_find(const LaneLedger *ledger, const char *id,
                     LaneEntry *out)
{
    int idx;
    if (!ledger || !out || !lane_id_valid(id))
        return -1;
    idx = find_index(ledger, id);
    if (idx < 0)
        return -1;
    *out = ledger->lanes[idx];
    return 0;
}

size_t lane_ledger_count_status(const LaneLedger *ledger,
                                LaneStatus status)
{
    size_t i;
    size_t count = 0;
    if (!ledger || !status_valid(status))
        return 0;
    for (i = 0; i < ledger->lane_count; i++) {
        if (ledger->lanes[i].status == status)
            count++;
    }
    return count;
}

int lane_ledger_next_open(const LaneLedger *ledger, LaneEntry *out)
{
    size_t i;
    int best = -1;

    if (!ledger || !out)
        return -1;
    for (i = 0; i < ledger->lane_count; i++) {
        int cmp = 0;
        if (ledger->lanes[i].status == LANE_DONE ||
            ledger->lanes[i].status == LANE_BLOCKED_OWNER)
            continue;
        if (best < 0 ||
            (lane_id_compare(ledger->lanes[i].id,
                             ledger->lanes[best].id, &cmp) == 0 &&
             cmp < 0))
            best = (int)i;
    }
    if (best < 0)
        return -1;
    *out = ledger->lanes[best];
    return 0;
}

int lane_ledger_tier_complete(const LaneLedger *ledger, int tier)
{
    uint64_t size = 0;
    uint64_t registered = 0;
    size_t i;

    if (!ledger || lane_tier_size(tier, &size) != 0)
        return 0;
    if (size > LANE_LEDGER_MAX_LANES)
        return 0;
    for (i = 0; i < ledger->lane_count; i++) {
        int lane_tier = 0;
        if (lane_id_tier(ledger->lanes[i].id, &lane_tier) != 0)
            return 0;
        if (lane_tier != tier)
            continue;
        if (ledger->lanes[i].status != LANE_DONE)
            return 0;
        registered++;
    }
    return registered == size;
}

static uint64_t fnv1a(uint64_t hash, const char *text)
{
    while (*text) {
        hash ^= (uint64_t)(unsigned char)*text++;
        hash *= 1099511628211ULL;
    }
    hash ^= 0xffu;
    hash *= 1099511628211ULL;
    return hash;
}

uint64_t lane_ledger_digest(const LaneLedger *ledger)
{
    uint64_t hash = 1469598103934665603ULL;
    size_t order[LANE_LEDGER_MAX_LANES];
    size_t i;
    size_t j;

    if (!ledger)
        return 0;
    for (i = 0; i < ledger->lane_count; i++)
        order[i] = i;
    for (i = 1; i < ledger->lane_count; i++) {
        size_t key = order[i];
        j = i;
        while (j > 0) {
            int cmp = 0;
            lane_id_compare(ledger->lanes[order[j - 1]].id,
                            ledger->lanes[key].id, &cmp);
            if (cmp <= 0)
                break;
            order[j] = order[j - 1];
            j--;
        }
        order[j] = key;
    }
    for (i = 0; i < ledger->lane_count; i++) {
        const LaneEntry *entry = &ledger->lanes[order[i]];
        char status_digit[2];
        status_digit[0] = (char)('0' + (int)entry->status);
        status_digit[1] = '\0';
        hash = fnv1a(hash, entry->id);
        hash = fnv1a(hash, entry->topic);
        hash = fnv1a(hash, status_digit);
        hash = fnv1a(hash, entry->evidence);
    }
    return hash;
}

const char *lane_status_name(LaneStatus status)
{
    switch (status) {
    case LANE_MISSING: return "MISSING";
    case LANE_RUNNING: return "RUNNING";
    case LANE_PARTIAL: return "PARTIAL";
    case LANE_STAGED: return "STAGED";
    case LANE_DONE: return "DONE";
    case LANE_BLOCKED_OWNER: return "BLOCKED-OWNER";
    case LANE_STATUS_COUNT: return "INVALID";
    }
    return "INVALID";
}
