#ifndef ALIGNMENT_H
#define ALIGNMENT_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#ifdef _MSC_VER
#define ALIGNED(n) __declspec(align(n))
#define ALIGNOF(t) __alignof(t)
#else
#include <stdalign.h>
#define ALIGNED(n) _Alignas(n)
#define ALIGNOF(t) _Alignof(t)
#endif

typedef struct {
    ALIGNED(64) char data[64];
} CacheLine;

typedef struct {
    int alignment_count;
    int last_alignment; /* power of two, 0 = unreported */
    int max_alignment;  /* power of two, 0 = unreported */
} AlignmentState;

void alignment_init(void* state);
void alignment_run(void* state);
void alignment_cleanup(void* state);

int alignment_get(AlignmentState* as);
/* Records exactly: a C alignment is a positive power of
 * two; anything else records nothing. */
void alignment_set(AlignmentState* as, int alignment);

/* Binary MSG_NOTIFY payload for alignment_handle_message:
 * producer-reported alignment records, recorded exactly;
 * nothing is aligned by message. */
typedef struct {
    int32_t alignment_count; /* >= 0, as reported */
    int32_t last_alignment;  /* power of two, 0 = unreported */
    int32_t max_alignment;   /* power of two, >= last */
} AlignmentReportMsg;

/* Real handler (dummy-handler tranche 27): MSG_NOTIFY
 * AlignmentReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int alignment_handle_message(const Message* msg);

AlignmentState* alignment_module_state(void);
Module* alignment_module(void);

#endif
