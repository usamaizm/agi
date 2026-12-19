#ifndef CREATE_H
#define CREATE_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_CREATIONS 16
/* Message-bounded content; longer content (to 255) via create_new. */
#define CREATE_REPORT_CONTENT_MAX 160

typedef enum {
    CREATE_NONE = 0,
    CREATE_CODE,
    CREATE_TEXT,
    CREATE_DATA,
    CREATE_FILE
} CreateType;

typedef struct {
    char name[64];
    CreateType type;
    char content[256];
    time_t created_at;
    int valid;
} Creation;

typedef struct {
    Creation creations[MAX_CREATIONS];
    int creation_count;
    CreateType last_type;
    char tmpl[128];
    int auto_validate;
} CreateState;

void create_init(void* state);
void create_run(void* state);
void create_cleanup(void* state);

/* Records a creation exactly; creates/validates nothing beyond
 * state. Name nonempty and unique, type CREATE_CODE..CREATE_FILE,
 * content recorded whole (never truncated). valid is set only
 * when the producer has asserted auto_validate; nothing here
 * validates. Returns 0, or -1 with state untouched. */
int create_new(CreateState* c, const char* name, CreateType type, const char* content);
int create_from_template(CreateState* c, const char* name, const char* tmpl);
char* create_get(CreateState* c, const char* name);

/* Binary MSG_NOTIFY payload: one producer-reported creation,
 * appended exactly; nothing is created or validated by message.
 * name nonempty zero-padded, type CREATE_CODE..CREATE_FILE,
 * content zero-padded (empty = unreported, message-bounded),
 * created_at >= 0 as reported (0 = unreported), valid exactly
 * 0 or 1. A duplicate name rejects. tmpl/auto_validate are
 * untouched; last_type records the reported type. */
typedef struct {
    char name[64];                          /* zero-padded */
    int32_t type;                           /* CreateType */
    char content[CREATE_REPORT_CONTENT_MAX]; /* zero-padded */
    int64_t created_at;                     /* >= 0 */
    int32_t valid;                          /* exactly 0 or 1 */
} CreateReportMsg;

/* Real handler (dummy-handler tranche 31): MSG_NOTIFY
 * CreateReportMsg appends the producer-reported creation
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int create_handle_message(const Message* msg);

CreateState* create_module_state(void);
Module* create_module(void);

#endif
