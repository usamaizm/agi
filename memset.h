#ifndef MEMSET_H
#define MEMSET_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <string.h>
#include <stddef.h>

typedef struct {
    int zero_count;
    size_t last_size;
    size_t bytes_zeroed;
} MemsetState;

void memset_init(void* state);
void memset_run(void* state);
void memset_cleanup(void* state);

/* Zeroes exactly size bytes and counts the operation
 * exactly. A NULL pointer returns NULL; size 0 returns the
 * pointer uncounted; a count that would overflow is
 * refused (NULL, nothing zeroed) rather than wrapped. */
void* memset_zero(void* ptr, size_t size);

#define memzero(s) memset((s), 0, sizeof(*(s)))
#define MAKE_ZERO(t) ((t){0})

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is zeroed by message. Counts
 * and sizes >= 0; with nothing zeroed, last_size and
 * bytes_zeroed are 0, and a reported zeroing carries a
 * nonzero last_size no larger than bytes_zeroed (equal
 * when zero_count is 1). */
typedef struct {
    int32_t zero_count;
    int64_t last_size;
    int64_t bytes_zeroed;
} MemsetReportMsg;

/* Real handler (dummy-handler tranche 33): MSG_NOTIFY
 * MemsetReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int memset_handle_message(const Message* msg);

MemsetState* memset_module_state(void);
Module* memset_module(void);

#endif
