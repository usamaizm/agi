#ifndef FEATURE_FLAG_H
#define FEATURE_FLAG_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define FEATURE_FLAG_NAME_MAX 64

typedef struct {
    char name[FEATURE_FLAG_NAME_MAX];
    int enabled;
    int experimental;
} FeatureFlagDescriptor;

typedef struct {
    FeatureFlagDescriptor current;
    int initialized;
} FeatureFlagState;

void feature_flag_init(void* state);
void feature_flag_run(void* state);
void feature_flag_cleanup(void* state);

void feature_flag_define(FeatureFlagState* ff, const char* name, int enabled);
void feature_flag_set_experimental(FeatureFlagState* ff, int experimental);
const FeatureFlagDescriptor* feature_flag_descriptor(FeatureFlagState* ff);

/* Binary MSG_NOTIFY payload for feature_flag_handle_message:
 * producer-reported flag descriptor, recorded exactly; nothing
 * is enabled or made experimental by message. An empty name
 * with both flags 0 reports no flag defined. Otherwise the
 * name is nonempty zero-padded text and both flags are
 * exactly 0 or 1. */
typedef struct {
    char name[FEATURE_FLAG_NAME_MAX]; /* zero-padded */
    int32_t enabled;                 /* exactly 0 or 1 */
    int32_t experimental;            /* exactly 0 or 1 */
} FeatureFlagReportMsg;

/* Real handler (dummy-handler tranche 30): MSG_NOTIFY
 * FeatureFlagReportMsg records the producer-reported state
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int feature_flag_handle_message(const Message* msg);

FeatureFlagState* feature_flag_module_state(void);
Module* feature_flag_module(void);

#endif

