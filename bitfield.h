#ifndef BITFIELD_H
#define BITFIELD_H

#include "module.h"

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
    int size_bytes;
    int bits_used;
} BitFieldState;

void bitfield_init(void* state);
void bitfield_run(void* state);
void bitfield_cleanup(void* state);

void bitfield_set_flags(BitFieldState* bs, int a, int b, int c);
int bitfield_get_flags(BitFieldState* bs);
int bitfield_set_count(BitFieldState* bs, unsigned int count);
unsigned int bitfield_get_count(BitFieldState* bs);

BitFieldState* bitfield_module_state(void);
Module* bitfield_module(void);

#endif
