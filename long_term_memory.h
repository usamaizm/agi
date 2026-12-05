#ifndef LONG_TERM_MEMORY_H
#define LONG_TERM_MEMORY_H

#include "resource.h"

#define LTM_FILE "ltm.dat"

void    ltm_init(void);
void    ltm_save(void);
void    ltm_close(void);
int     ltm_store(resource* r);
resource* ltm_load(uint32_t id);
int     ltm_delete(uint32_t id);
int     ltm_count(void);
int     ltm_all_of_type(uint32_t type, resource*** out, int max);
int     ltm_query(const char* key, const char* value, resource*** out, int max);
int     ltm_next_id(void);

#endif
