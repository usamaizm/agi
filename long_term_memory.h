#ifndef LONG_TERM_MEMORY_H
#define LONG_TERM_MEMORY_H

#include "resource.h"
#include "agi_error.h"

#define LTM_FILE "ltm.dat"

/* AGI_OK when the store loaded (a missing file is an empty store, not an
 * error); AGI_ERR_IO on a truncated/corrupt file; AGI_ERR_NOMEM if an
 * allocation failed while loading. Whatever loaded stays loaded. */
agi_status ltm_init(void);
/* AGI_OK when the whole store was written and closed cleanly. */
agi_status ltm_save(void);
void    ltm_close(void);
int     ltm_store(resource* r);
resource* ltm_load(uint32_t id);
int     ltm_delete(uint32_t id);
int     ltm_count(void);
int     ltm_all_of_type(uint32_t type, resource*** out, int max);
int     ltm_query(const char* key, const char* value, resource*** out, int max);
int     ltm_next_id(void);

#endif
