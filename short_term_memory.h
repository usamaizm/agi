#ifndef SHORT_TERM_MEMORY_H
#define SHORT_TERM_MEMORY_H

#include "resource.h"

#define STM_DEFAULT_CAPACITY 256

typedef struct {
    uint32_t id;
    uint64_t last_access;
} stm_entry;

typedef struct {
    int      capacity;
    resource** slots;
    stm_entry* entries;
    int      count;
    int      hits;
    int      misses;
    int      evictions;
} stm_state;

void    stm_init(int capacity);
void    stm_close(void);
resource* stm_get(uint32_t id);
int     stm_put(resource* r);
void    stm_evict(void);
void    stm_flush(void);
stm_state* stm_get_state(void);

#endif
