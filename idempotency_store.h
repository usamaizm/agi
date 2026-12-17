#ifndef IDEMPOTENCY_STORE_H
#define IDEMPOTENCY_STORE_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "durable_journal.h"

#define IDEMPOTENCY_CAPACITY 128
#define IDEMPOTENCY_KEY 448
#define IDEMPOTENCY_FINGERPRINT 96
#define IDEMPOTENCY_RESULT 256

typedef enum {
    IDEMPOTENCY_NEW = 0,
    IDEMPOTENCY_IN_PROGRESS,
    IDEMPOTENCY_REPLAY,
    IDEMPOTENCY_CONFLICT,
    IDEMPOTENCY_FULL,
    IDEMPOTENCY_IO_ERROR
} IdempotencyDecision;

typedef enum {
    IDEMPOTENCY_PENDING = 0,
    IDEMPOTENCY_SUCCEEDED,
    IDEMPOTENCY_FAILED
} IdempotencyStatus;

typedef struct {
    char key[IDEMPOTENCY_KEY];
    char fingerprint[IDEMPOTENCY_FINGERPRINT];
    char result[IDEMPOTENCY_RESULT];
    IdempotencyStatus status;
} IdempotencyEntry;

typedef struct {
    IdempotencyEntry entries[IDEMPOTENCY_CAPACITY];
    size_t count;
    uint64_t rejected;
    atomic_bool lock;
    bool journal_enabled;
    bool closing;
    DurableJournal journal;
} IdempotencyStore;

/* Initialize before sharing the store with worker threads. */
void idempotency_store_init(IdempotencyStore *store);
/* Open a private, append-only journal and restore pending/completed entries. */
bool idempotency_store_open(IdempotencyStore *store, const char *journal_path);
void idempotency_store_close(IdempotencyStore *store);
bool idempotency_store_is_durable(IdempotencyStore *store);
IdempotencyDecision idempotency_begin(
    IdempotencyStore *store, const char *key, const char *fingerprint);
IdempotencyDecision idempotency_begin_durable(
    IdempotencyStore *store, const char *key, const char *fingerprint);
bool idempotency_finish(
    IdempotencyStore *store, const char *key, bool success, const char *result);
/* Copies an entry while holding the store lock; no internal pointer escapes. */
bool idempotency_get_copy(
    IdempotencyStore *store, const char *key, IdempotencyEntry *entry);

#endif
