/*
 * ids.c — the set of currently recorded ids. Recording is
 * exact: duplicates reject, recycled slots are not valid ids,
 * and issuance never hands out an id that is already recorded.
 */
#include "ids.h"
#include <string.h>

static IdsState ids_state = {0};

void ids_init(void* state) {
    IdsState* is = (IdsState*)state;
    if (!is) return;
    memset(is, 0, sizeof(IdsState));
    is->max = MAX_IDS;
}

void ids_run(void* state) {
    (void)state;
}

void ids_cleanup(void* state) {
    (void)state;
}

static int ids_capacity(const IdsState* is) {
    if (!is || is->max < 1) return 0;
    return is->max > MAX_IDS ? MAX_IDS : is->max;
}

int ids_is_valid(IdsState* is, int id) {
    if (!is || id < 1) return 0;
    for (int i = 0; i < is->count && i < MAX_IDS; i++) {
        if (is->issued_ids[i] == id) return 1;
    }
    return 0;
}

int ids_count(IdsState* is) {
    if (!is) return 0;
    int active = 0;
    for (int i = 0; i < is->count && i < MAX_IDS; i++) {
        if (is->issued_ids[i] > 0) active++;
    }
    return active;
}

/* Record id in a recycled slot if one exists, else append.
 * Returns 0 on success, -1 when full. Caller validated id. */
static int ids_record(IdsState* is, int id) {
    for (int i = 0; i < is->count && i < MAX_IDS; i++) {
        if (is->issued_ids[i] <= 0) {
            is->issued_ids[i] = id;
            return 0;
        }
    }
    if (is->count >= ids_capacity(is)) return -1;
    is->issued_ids[is->count++] = id;
    return 0;
}

int ids_issue(IdsState* is) {
    if (!is || ids_count(is) >= ids_capacity(is)) return -1;
    for (int candidate = 1; candidate <= MAX_IDS + 1; candidate++) {
        if (!ids_is_valid(is, candidate)) {
            return ids_record(is, candidate) == 0 ? candidate : -1;
        }
    }
    return -1;
}

void ids_recycle(IdsState* is, int id) {
    if (!is || id < 1) return;
    for (int i = 0; i < is->count && i < MAX_IDS; i++) {
        if (is->issued_ids[i] == id) {
            is->issued_ids[i] = -1;
            is->recycled_count++;
            return;
        }
    }
}

int ids_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IdsRecordMsg)) {
        return -1;
    }
    IdsRecordMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.id < 1 || ids_is_valid(&ids_state, payload.id) ||
        ids_count(&ids_state) >= ids_capacity(&ids_state)) {
        return -1;
    }
    return ids_record(&ids_state, payload.id);
}

IdsState* ids_module_state(void) {
    return &ids_state;
}

Module* ids_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ids", &ids_state, ids_init, ids_run,
                      ids_cleanup);
    }
    return &m;
}
