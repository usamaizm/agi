#ifndef CONFIG_H
#define CONFIG_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <stdbool.h>
#include <time.h>

#define MAX_CONFIG_ENTRIES 64
#define CONFIG_KEY_MAX 32
#define CONFIG_VALUE_MAX 64

typedef struct {
    char key[CONFIG_KEY_MAX];
    char value[CONFIG_VALUE_MAX];
    bool modified;
} ConfigEntry;

typedef struct {
    ConfigEntry entries[MAX_CONFIG_ENTRIES];
    int entry_count;
    time_t last_load;
    time_t last_save;
    char config_path[128];
    bool auto_save;
} ConfigState;

void config_init(void* state);
void config_run(void* state);
void config_cleanup(void* state);

int config_set(ConfigState* c, const char* key, const char* value);
const char* config_get(ConfigState* c, const char* key);
int config_load(ConfigState* c, const char* path);
int config_save(ConfigState* c, const char* path);

/* Binary MSG_NOTIFY payload for config_handle_message: one
 * producer-reported entry, appended exactly; nothing is
 * loaded, saved, or set by message beyond the report. key
 * is nonempty zero-padded text, value zero-padded text
 * (empty = unreported), modified exactly 0 or 1. A
 * duplicate key rejects. */
typedef struct {
    char key[CONFIG_KEY_MAX];     /* zero-padded */
    char value[CONFIG_VALUE_MAX]; /* zero-padded */
    int32_t modified;             /* exactly 0 or 1 */
} ConfigReportMsg;

/* Real handler (dummy-handler tranche 30): MSG_NOTIFY
 * ConfigReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int config_handle_message(const Message* msg);

ConfigState* config_module_state(void);
Module* config_module(void);

#endif
