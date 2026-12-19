#ifndef ORGANIZE_H
#define ORGANIZE_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_ORGANIZERS 16

typedef enum {
    ORG_NONE = 0,
    ORG_SORT_BY_NAME,
    ORG_SORT_BY_DATE,
    ORG_SORT_BY_SIZE,
    ORG_SORT_BY_TYPE,
    ORG_GROUP_BY
} OrganizeType;

typedef struct {
    char item[64];
    char category[32];
    int priority;
    time_t timestamp;
} OrganizeItem;

typedef struct {
    OrganizeItem items[MAX_ORGANIZERS];
    int item_count;
    OrganizeType type;
    char last_operation[32];
    int auto_organize;
} OrganizeState;

void organize_init(void* state);
void organize_run(void* state);
void organize_cleanup(void* state);

/* Records an item exactly. Item nonempty; a duplicate
 * item+category pair rejects; category empty = uncategorized;
 * text recorded whole, never truncated. */
int organize_add(OrganizeState* o, const char* item, const char* category, int priority);
/* Sorts by priority descending for ORG_SORT_* types (the only
 * ordering the recorded fields support); other types are
 * ignored with state untouched. */
void organize_sort(OrganizeState* o, OrganizeType type);
/* Groups by category (then item) when field is "category";
 * any other field is ignored with state untouched, never
 * claimed grouped. */
void organize_group(OrganizeState* o, const char* field);

/* Binary MSG_NOTIFY payload: one producer-reported item,
 * appended exactly; nothing is sorted or grouped by message.
 * item nonempty zero-padded, category zero-padded (empty =
 * uncategorized), priority as reported, timestamp >= 0 as
 * reported (0 = unreported). A duplicate item+category pair
 * rejects. type/last_operation/auto_organize are untouched. */
typedef struct {
    char item[64];      /* zero-padded */
    char category[32];  /* zero-padded */
    int32_t priority;   /* as reported */
    int64_t timestamp;  /* >= 0 */
} OrganizeReportMsg;

/* Real handler (dummy-handler tranche 31): MSG_NOTIFY
 * OrganizeReportMsg appends the producer-reported item
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int organize_handle_message(const Message* msg);

OrganizeState* organize_module_state(void);
Module* organize_module(void);

#endif
