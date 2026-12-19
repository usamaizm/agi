#ifndef BITFIELD_H
#define BITFIELD_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    unsigned int flag_a : 1;
    unsigned int flag_b : 1;
    unsigned int flag_c : 1;
    unsigned int count  : 5;
    unsigned int id     : 8;
    int pad;
} BitField;

typedef struct {
    BitField bf;
    int size_bytes; /* derived: sizeof(BitField) */
    int bits_used;  /* derived: 1+1+1+5+8 = 16 */
} BitFieldState;

void bitfield_init(void* state);
void bitfield_run(void* state);
void bitfield_cleanup(void* state);

/* Applies only when each flag is exactly 0 or 1;
 * anything else leaves state untouched (no coercion). */
void bitfield_set_flags(BitFieldState* bs, int a, int b, int c);
/* Packed flags (a<<2)|(b<<1)|c, or -1 for NULL. */
int bitfield_get_flags(BitFieldState* bs);
int bitfield_set_count(BitFieldState* bs, unsigned int count);
/* Count, or UINT_MAX for NULL (outside the 0..31 range). */
unsigned int bitfield_get_count(BitFieldState* bs);

/* Binary MSG_NOTIFY payload for bitfield_handle_message:
 * producer-reported fields, recorded exactly; nothing
 * is packed by message. */
typedef struct {
    int32_t flag_a;  /* 0 or 1 */
    int32_t flag_b;  /* 0 or 1 */
    int32_t flag_c;  /* 0 or 1 */
    uint32_t count;  /* <= 31 */
    uint32_t id;     /* <= 255 */
} BitfieldReportMsg;

/* Real handler (dummy-handler tranche 28): MSG_NOTIFY
 * BitfieldReportMsg records the producer-reported
 * fields exactly and derives size_bytes/bits_used.
 * Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int bitfield_handle_message(const Message* msg);

BitFieldState* bitfield_module_state(void);
Module* bitfield_module(void);

#endif
