#ifndef PACK_H
#define PACK_H

#include "module.h"
#include <stddef.h>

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
    size_t last_size;
} PackState;

void pack_init(void* state);
void pack_run(void* state);
void pack_cleanup(void* state);

size_t pack_sizeof(PackState* ps, const char* label, size_t normal_size, size_t packed_size);
float pack_get_savings(PackState* ps);

PackState* pack_module_state(void);
Module* pack_module(void);

#endif
