#ifndef IDEMPOTENCY_STORE_H
#define IDEMPOTENCY_STORE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define IDEMPOTENCY_CAPACITY 128
#define IDEMPOTENCY_KEY 80
#define IDEMPOTENCY_FINGERPRINT 96
#define IDEMPOTENCY_RESULT 128
typedef enum { IDEMPOTENCY_NEW=0, IDEMPOTENCY_IN_PROGRESS, IDEMPOTENCY_REPLAY, IDEMPOTENCY_CONFLICT, IDEMPOTENCY_FULL } IdempotencyDecision;
typedef enum { IDEMPOTENCY_PENDING=0, IDEMPOTENCY_SUCCEEDED, IDEMPOTENCY_FAILED } IdempotencyStatus;
typedef struct { char key[IDEMPOTENCY_KEY],fingerprint[IDEMPOTENCY_FINGERPRINT],result[IDEMPOTENCY_RESULT]; IdempotencyStatus status; } IdempotencyEntry;
typedef struct { IdempotencyEntry entries[IDEMPOTENCY_CAPACITY]; size_t count; uint64_t rejected; } IdempotencyStore;
void idempotency_store_init(IdempotencyStore *store);
IdempotencyDecision idempotency_begin(IdempotencyStore *store,const char *key,const char *fingerprint);
bool idempotency_finish(IdempotencyStore *store,const char *key,bool success,const char *result);
const IdempotencyEntry *idempotency_get(const IdempotencyStore *store,const char *key);
#endif
