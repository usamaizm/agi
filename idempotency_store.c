#include "idempotency_store.h"

#include <string.h>

#define IDEMPOTENCY_JOURNAL_BEGIN 1u
#define IDEMPOTENCY_JOURNAL_FINISH 2u
#define IDEMPOTENCY_JOURNAL_VERSION 1u
#define IDEMPOTENCY_BEGIN_HEADER 5u
#define IDEMPOTENCY_FINISH_HEADER 6u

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

static void put_u16(unsigned char *out, uint16_t value) {
    out[0] = (unsigned char)(value >> 8);
    out[1] = (unsigned char)value;
}

static uint16_t get_u16(const unsigned char *in) {
    return (uint16_t)(((uint16_t)in[0] << 8) | (uint16_t)in[1]);
}

static IdempotencyEntry *find_entry(IdempotencyStore *store,
                                    const char *key) {
    size_t i;
    for (i = 0; i < store->count; ++i) {
        if (strcmp(store->entries[i].key, key) == 0)
            return &store->entries[i];
    }
    return NULL;
}

static bool journal_append_begin(IdempotencyStore *store,
                                 const char *key, const char *fingerprint) {
    unsigned char payload[JOURNAL_PAYLOAD_MAX];
    size_t key_length = strlen(key);
    size_t fingerprint_length = strlen(fingerprint);
    size_t length = IDEMPOTENCY_BEGIN_HEADER +
                    key_length + fingerprint_length;
    if (length > sizeof(payload)) return false;
    payload[0] = IDEMPOTENCY_JOURNAL_VERSION;
    put_u16(payload + 1, (uint16_t)key_length);
    put_u16(payload + 3, (uint16_t)fingerprint_length);
    memcpy(payload + IDEMPOTENCY_BEGIN_HEADER, key, key_length);
    memcpy(payload + IDEMPOTENCY_BEGIN_HEADER + key_length,
           fingerprint, fingerprint_length);
    return durable_journal_append(&store->journal,
                                  IDEMPOTENCY_JOURNAL_BEGIN,
                                  payload, length);
}

static bool journal_append_finish(IdempotencyStore *store,
                                  const char *key, bool success,
                                  const char *result) {
    unsigned char payload[JOURNAL_PAYLOAD_MAX];
    size_t key_length = strlen(key);
    size_t result_length = strlen(result);
    size_t length = IDEMPOTENCY_FINISH_HEADER + key_length + result_length;
    if (length > sizeof(payload)) return false;
    payload[0] = IDEMPOTENCY_JOURNAL_VERSION;
    payload[1] = success ? IDEMPOTENCY_SUCCEEDED : IDEMPOTENCY_FAILED;
    put_u16(payload + 2, (uint16_t)key_length);
    put_u16(payload + 4, (uint16_t)result_length);
    memcpy(payload + IDEMPOTENCY_FINISH_HEADER, key, key_length);
    memcpy(payload + IDEMPOTENCY_FINISH_HEADER + key_length,
           result, result_length);
    return durable_journal_append(&store->journal,
                                  IDEMPOTENCY_JOURNAL_FINISH,
                                  payload, length);
}

static bool replay_idempotency_record(void *context, uint64_t sequence,
                                      uint32_t type,
                                      const unsigned char *payload,
                                      size_t length) {
    IdempotencyStore *store = context;
    size_t key_length, value_length;
    IdempotencyEntry *entry;
    (void)sequence;
    if (!store || !payload || length == 0 ||
        payload[0] != IDEMPOTENCY_JOURNAL_VERSION)
        return false;
    if (type == IDEMPOTENCY_JOURNAL_BEGIN) {
        if (length < IDEMPOTENCY_BEGIN_HEADER) return false;
        key_length = get_u16(payload + 1);
        value_length = get_u16(payload + 3);
        if (key_length == 0 || key_length >= IDEMPOTENCY_KEY ||
            value_length == 0 ||
            value_length >= IDEMPOTENCY_FINGERPRINT ||
            length != IDEMPOTENCY_BEGIN_HEADER + key_length + value_length ||
            memchr(payload + IDEMPOTENCY_BEGIN_HEADER, '\0', key_length) ||
            memchr(payload + IDEMPOTENCY_BEGIN_HEADER + key_length,
                   '\0', value_length) ||
            store->count == IDEMPOTENCY_CAPACITY)
            return false;
        {
            char key[IDEMPOTENCY_KEY];
            memcpy(key, payload + IDEMPOTENCY_BEGIN_HEADER, key_length);
            key[key_length] = '\0';
            if (find_entry(store, key)) return false;
            entry = &store->entries[store->count++];
            memset(entry, 0, sizeof(*entry));
            memcpy(entry->key, key, key_length + 1);
            memcpy(entry->fingerprint,
                   payload + IDEMPOTENCY_BEGIN_HEADER + key_length,
                   value_length);
            entry->fingerprint[value_length] = '\0';
            entry->status = IDEMPOTENCY_PENDING;
        }
        return true;
    }
    if (type == IDEMPOTENCY_JOURNAL_FINISH) {
        IdempotencyStatus status;
        if (length < IDEMPOTENCY_FINISH_HEADER) return false;
        status = (IdempotencyStatus)payload[1];
        key_length = get_u16(payload + 2);
        value_length = get_u16(payload + 4);
        if ((status != IDEMPOTENCY_SUCCEEDED &&
             status != IDEMPOTENCY_FAILED) ||
            key_length == 0 || key_length >= IDEMPOTENCY_KEY ||
            value_length >= IDEMPOTENCY_RESULT ||
            length != IDEMPOTENCY_FINISH_HEADER + key_length + value_length ||
            memchr(payload + IDEMPOTENCY_FINISH_HEADER, '\0', key_length) ||
            memchr(payload + IDEMPOTENCY_FINISH_HEADER + key_length,
                   '\0', value_length))
            return false;
        {
            char key[IDEMPOTENCY_KEY];
            memcpy(key, payload + IDEMPOTENCY_FINISH_HEADER, key_length);
            key[key_length] = '\0';
            entry = find_entry(store, key);
        }
        if (!entry || entry->status != IDEMPOTENCY_PENDING) return false;
        memcpy(entry->result,
               payload + IDEMPOTENCY_FINISH_HEADER + key_length,
               value_length);
        entry->result[value_length] = '\0';
        entry->status = status;
        return true;
    }
    return false;
}

void idempotency_store_init(IdempotencyStore *store) {
    if (!store) return;
    memset(store->entries, 0, sizeof(store->entries));
    store->count = 0;
    store->rejected = 0;
    atomic_init(&store->lock, false);
    store->journal_enabled = false;
    store->closing = false;
    memset(store->journal.path, 0, sizeof(store->journal.path));
    store->journal.next_sequence = 1;
    store->journal.records_written = 0;
    store->journal.rejected = 0;
    atomic_init(&store->journal.lock, false);
}

bool idempotency_store_open(IdempotencyStore *store,
                            const char *journal_path) {
    if (!store || !journal_path || !journal_path[0]) return false;
    idempotency_store_init(store);
    if (!durable_journal_open(&store->journal, journal_path) ||
        store->journal.rejected != 0) {
        store->rejected++;
        return false;
    }
    (void)durable_journal_replay(&store->journal,
                                 replay_idempotency_record, store);
    if (store->journal.rejected != 0) {
        store->rejected++;
        return false;
    }
    store->journal_enabled = true;
    store->closing = false;
    return true;
}

void idempotency_store_close(IdempotencyStore *store) {
    if (!store) return;
    store_lock(store);
    store->closing = true;
    store->journal_enabled = false;
    store_unlock(store);
}

bool idempotency_store_is_durable(IdempotencyStore *store) {
    bool ready;
    if (!store) return false;
    store_lock(store);
    ready = store->journal_enabled && store->journal.rejected == 0;
    store_unlock(store);
    return ready;
}

static IdempotencyDecision idempotency_begin_internal(
    IdempotencyStore *store, const char *key, const char *fingerprint,
    bool require_durable) {
    IdempotencyDecision decision = IDEMPOTENCY_CONFLICT;
    if (!store) return IDEMPOTENCY_CONFLICT;
    store_lock(store);
    if (store->closing) {
        decision = IDEMPOTENCY_IO_ERROR;
        goto done;
    }
    if (require_durable &&
        (!store->journal_enabled || store->journal.rejected != 0)) {
        decision = IDEMPOTENCY_IO_ERROR;
        goto done;
    }
    if (!valid(key, IDEMPOTENCY_KEY) ||
        !valid(fingerprint, IDEMPOTENCY_FINGERPRINT)) {
        store->rejected++;
        goto done;
    }
    {
        IdempotencyEntry *entry = find_entry(store, key);
        if (entry) {
            if (strcmp(entry->fingerprint, fingerprint) != 0) {
                store->rejected++;
                goto done;
            }
            decision = entry->status == IDEMPOTENCY_PENDING ?
                       IDEMPOTENCY_IN_PROGRESS : IDEMPOTENCY_REPLAY;
            goto done;
        }
    }
    if (store->count == IDEMPOTENCY_CAPACITY) {
        store->rejected++;
        decision = IDEMPOTENCY_FULL;
        goto done;
    }
    if (store->journal_enabled &&
        !journal_append_begin(store, key, fingerprint)) {
        store->rejected++;
        decision = IDEMPOTENCY_IO_ERROR;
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

IdempotencyDecision idempotency_begin(
    IdempotencyStore *store, const char *key, const char *fingerprint) {
    return idempotency_begin_internal(store, key, fingerprint, false);
}

IdempotencyDecision idempotency_begin_durable(
    IdempotencyStore *store, const char *key, const char *fingerprint) {
    return idempotency_begin_internal(store, key, fingerprint, true);
}

bool idempotency_finish(
    IdempotencyStore *store, const char *key, bool success, const char *result) {
    bool finished = false;
    if (!store) return false;
    store_lock(store);
    if (store->closing) goto done;
    if (!valid(key, IDEMPOTENCY_KEY) ||
        !bounded_length(result, IDEMPOTENCY_RESULT, NULL))
        goto done;
    {
        IdempotencyEntry *entry = find_entry(store, key);
        if (!entry || entry->status != IDEMPOTENCY_PENDING) goto done;
        if (store->journal_enabled &&
            !journal_append_finish(store, key, success, result)) {
            store->rejected++;
            goto done;
        }
        memcpy(entry->result, result, strlen(result) + 1);
        entry->status = success ? IDEMPOTENCY_SUCCEEDED : IDEMPOTENCY_FAILED;
        finished = true;
    }
done:
    store_unlock(store);
    return finished;
}

bool idempotency_get_copy(
    IdempotencyStore *store, const char *key, IdempotencyEntry *entry) {
    bool found = false;
    if (!store || !entry) return false;
    store_lock(store);
    if (!valid(key, IDEMPOTENCY_KEY)) goto done;
    {
        IdempotencyEntry *stored = find_entry(store, key);
        if (!stored) goto done;
        *entry = *stored;
        found = true;
    }
done:
    store_unlock(store);
    return found;
}
