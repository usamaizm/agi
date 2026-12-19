#ifndef FEATURE_FLAGS_H
#define FEATURE_FLAGS_H

#include "feature_flag.h"
#include <stdint.h>

#define FEATURE_FLAGS_MAX 256

typedef struct {
    FeatureFlagDescriptor entries[FEATURE_FLAGS_MAX];
    int flag_count;
    int enabled_count;
} FeatureFlagsState;

void feature_flags_init(void* state);
void feature_flags_run(void* state);
void feature_flags_cleanup(void* state);

int feature_flags_add(FeatureFlagsState* ffs, const FeatureFlagDescriptor* descriptor);
int feature_flags_set_enabled(FeatureFlagsState* ffs, const char* name, int enabled);
int feature_flags_is_enabled(FeatureFlagsState* ffs, const char* name);

/* Binary MSG_NOTIFY payload for feature_flags_handle_message:
 * one producer-reported flag descriptor, appended exactly;
 * nothing is enabled or made experimental by message. The
 * name is nonempty zero-padded text and both flags are
 * exactly 0 or 1. A duplicate name rejects. */
typedef struct {
    char name[FEATURE_FLAG_NAME_MAX]; /* zero-padded */
    int32_t enabled;                 /* exactly 0 or 1 */
    int32_t experimental;            /* exactly 0 or 1 */
} FeatureFlagsReportMsg;

/* Real handler (dummy-handler tranche 30): MSG_NOTIFY
 * FeatureFlagsReportMsg appends the producer-reported entry
 * exactly, enabled_count exact on append. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int feature_flags_handle_message(const Message* msg);

FeatureFlagsState* feature_flags_module_state(void);
Module* feature_flags_module(void);

#endif

