#ifndef PACK_H
#define PACK_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#ifdef _MSC_VER
#define PACKED
#pragma pack(push, 1)
#else
#define PACKED __attribute__((packed))
#endif

typedef struct {
    char a;
    int b;
    short c;
} PACKED PackedData;

#ifdef _MSC_VER
#pragma pack(pop)
#endif

typedef struct {
    int pack_count;
    size_t bytes_saved;
    size_t last_size; /* last packed size, 0 = unreported */
} PackState;

void pack_init(void* state);
void pack_run(void* state);
void pack_cleanup(void* state);

/* Records one producer-measured packing exactly and
 * returns packed_size. Rejects (0, state untouched) a
 * missing label, a zero size, or a packed size larger
 * than the normal size instead of claiming a saving. */
size_t pack_sizeof(PackState* ps, const char* label, size_t normal_size, size_t packed_size);
/* Mean bytes saved per record, or -1 when unreported. */
float pack_get_savings(PackState* ps);

/* Binary MSG_NOTIFY payload for pack_handle_message:
 * producer-reported packing totals, recorded exactly;
 * nothing is packed by message. */
typedef struct {
    int32_t pack_count;    /* >= 0, as reported */
    uint64_t bytes_saved;  /* exact total, as reported */
    uint64_t last_size;    /* > 0 when pack_count > 0 */
} PackReportMsg;

/* Real handler (dummy-handler tranche 27): MSG_NOTIFY
 * PackReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int pack_handle_message(const Message* msg);

PackState* pack_module_state(void);
Module* pack_module(void);

#endif
