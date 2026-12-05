#ifndef ALIGNMENT_H
#define ALIGNMENT_H

#include "module.h"
#include <stddef.h>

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
    int last_alignment;
    int max_alignment;
} AlignmentState;

void alignment_init(void* state);
void alignment_run(void* state);
void alignment_cleanup(void* state);

int alignment_get(AlignmentState* as);
void alignment_set(AlignmentState* as, int alignment);

AlignmentState* alignment_module_state(void);
Module* alignment_module(void);

#endif
