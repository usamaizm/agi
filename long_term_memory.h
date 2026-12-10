#ifndef LONG_TERM_MEMORY_H
#define LONG_TERM_MEMORY_H

#include "resource.h"
#include "error.h"

#define LTM_FILE "ltm.dat"

/* AGI_OK when the store loaded (a missing file is an empty store, not an
 * error); AGI_ERR_IO on a truncated/corrupt file; AGI_ERR_NOMEM if an
 * allocation failed while loading. A failed load leaves the previous
 * pool untouched (first init: empty) — a reload must never corrupt
 * live state with a partial pool. A successful load replaces the pool;
 * calling init twice on the same file does not duplicate records. */
agi_status ltm_init(void);
/* Re-read ltm.dat into the live resource cache, with the same
 * contract as ltm_init: AGI_OK when the pool was replaced (a missing
 * file keeps the current pool and is not an error), AGI_ERR_IO /
 * AGI_ERR_NOMEM on failure with the live pool untouched. This fixes
 * persistence completeness for the resource cache only — ltm.dat is
 * not a knowledge store and its reload does not touch any assertion. */
agi_status ltm_reload(void);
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
