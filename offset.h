#ifndef OFFSET_H
#define OFFSET_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define OFFSETOF(t, member) offsetof(t, member)
#define CONTAINER_OF(ptr, type, member) ((type*)((char*)(ptr) - offsetof(type, member)))

typedef struct {
    int offset_count;
    size_t last_offset;
    size_t last_struct_size; /* 0 = unreported */
} OffsetState;

void offset_init(void* state);
void offset_run(void* state);
void offset_cleanup(void* state);

/* Records one producer-measured member offset exactly
 * and returns it. Rejects ((size_t)-1, state untouched)
 * a missing member name or an offset outside a reported
 * struct size. */
size_t offset_calc(OffsetState* os, size_t offset, const char* member);
/* Last recorded offset, or (size_t)-1 when no state. */
size_t offset_get(OffsetState* os);
int offset_container_of_demo(OffsetState* os);

/* Binary MSG_NOTIFY payload for offset_handle_message:
 * producer-reported offset totals, recorded exactly;
 * no layout is computed by message. */
typedef struct {
    int32_t offset_count;     /* >= 0, as reported */
    uint64_t last_offset;     /* as reported */
    uint64_t last_struct_size; /* 0 = unreported; when
        reported, last_offset lies inside it */
} OffsetReportMsg;

/* Real handler (dummy-handler tranche 27): MSG_NOTIFY
 * OffsetReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int offset_handle_message(const Message* msg);

OffsetState* offset_module_state(void);
Module* offset_module(void);

#endif
