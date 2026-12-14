#include "idempotency_store.h"

#include <string.h>

static bool bounded_length(const char *value, size_t capacity,
                            size_t *length) {
    size_t i;
    if (!value) return false;
    for (i = 0; i < capacity; ++i) {
        if (value[i] == '\0') {
            if (length) *length = i;
            return true;
        }
    }
    return false;
}

static bool valid(const char *value, size_t capacity) {
    size_t length = 0;
    return bounded_length(value, capacity, &length) && length != 0;
}

static void store_lock(IdempotencyStore *store) {
    bool expected = false;
    while (!atomic_compare_exchange_weak_explicit(
        &store->lock, &expected, true,
        memory_order_acquire, memory_order_relaxed))
        expected = false;
}

static void store_unlock(IdempotencyStore *store) {
    atomic_store_explicit(&store->lock, false, memory_order_release);
}

void idempotency_store_init(IdempotencyStore *store) {
    if (!store) return;
    memset(store->entries, 0, sizeof(store->entries));
    store->count = 0;
    store->rejected = 0;
    atomic_init(&store->lock, false);
}

IdempotencyDecision idempotency_begin(
    IdempotencyStore *store, const char *key, const char *fingerprint) {
    size_t i;
    IdempotencyDecision decision = IDEMPOTENCY_CONFLICT;
    if (!store) return IDEMPOTENCY_CONFLICT;
    store_lock(store);
    if (!valid(key, IDEMPOTENCY_KEY) ||
        !valid(fingerprint, IDEMPOTENCY_FINGERPRINT)) {
        store->rejected++;
        goto done;
    }
    for (i = 0; i < store->count; ++i) {
        IdempotencyEntry *entry = &store->entries[i];
        if (strcmp(entry->key, key) != 0) continue;
        if (strcmp(entry->fingerprint, fingerprint) != 0) {
            store->rejected++;
            goto done;
        }
        decision = entry->status == IDEMPOTENCY_PENDING ?
                   IDEMPOTENCY_IN_PROGRESS : IDEMPOTENCY_REPLAY;
        goto done;
    }
    if (store->count == IDEMPOTENCY_CAPACITY) {
        store->rejected++;
        decision = IDEMPOTENCY_FULL;
        goto done;
    }
    {
        IdempotencyEntry *entry = &store->entries[store->count++];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->key, key, strlen(key) + 1);
        memcpy(entry->fingerprint, fingerprint, strlen(fingerprint) + 1);
        entry->status = IDEMPOTENCY_PENDING;
    }
    decision = IDEMPOTENCY_NEW;
done:
    store_unlock(store);
    return decision;
}

bool idempotency_finish(
    IdempotencyStore *store, const char *key, bool success, const char *result) {
    size_t i;
    bool finished = false;
    if (!store) return false;
    store_lock(store);
    if (!valid(key, IDEMPOTENCY_KEY) ||
        !bounded_length(result, IDEMPOTENCY_RESULT, NULL))
        goto done;
    for (i = 0; i < store->count; ++i) {
        IdempotencyEntry *entry = &store->entries[i];
        if (strcmp(entry->key, key) != 0) continue;
        if (entry->status != IDEMPOTENCY_PENDING) break;
        memcpy(entry->result, result, strlen(result) + 1);
        entry->status = success ? IDEMPOTENCY_SUCCEEDED : IDEMPOTENCY_FAILED;
        finished = true;
        break;
    }
done:
    store_unlock(store);
    return finished;
}

bool idempotency_get_copy(
    IdempotencyStore *store, const char *key, IdempotencyEntry *entry) {
    size_t i;
    bool found = false;
    if (!store || !entry) return false;
    store_lock(store);
    if (!valid(key, IDEMPOTENCY_KEY)) goto done;
    for (i = 0; i < store->count; ++i) {
        if (strcmp(store->entries[i].key, key) != 0) continue;
        *entry = store->entries[i];
        found = true;
        break;
    }
done:
    store_unlock(store);
    return found;
}
