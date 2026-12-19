#ifndef SPINE_H
#define SPINE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define SPINE_MAX_MODULES 256
#define SPINE_MODULE_NAME_MAX 64

typedef enum {
    SPINE_TIER_UNKNOWN = 0,
    SPINE_TIER_CORE,
    SPINE_TIER_COGNITION,
    SPINE_TIER_SELF_IMPROVEMENT,
    SPINE_TIER_SUPPORT,
    SPINE_TIER_EXPERIMENTAL,
    SPINE_TIER_DEPRECATED
} SpineTier;

typedef struct {
    char module_name[SPINE_MODULE_NAME_MAX];
    SpineTier tier;
    int enabled;
    int advisory_only;
} SpineEntry;

typedef struct {
    SpineEntry entries[SPINE_MAX_MODULES];
    int entry_count;
    int core_count;
    int support_count;
    int experimental_count;
} SpineState;

/* Seeds the declared tier classification only; nothing is
 * enabled by fiat and the derived counts are exact on
 * init, not only after a tick. */
void spine_init(void* state);
void spine_run(void* state);
void spine_cleanup(void* state);

/* Records the tier exactly; a name that does not fit
 * whole or a tier outside the enum rejects untouched
 * instead of truncating into a collision. A new entry is
 * neither enabled nor advisory until explicitly set. */
int spine_set_tier(SpineState* sp, const char* module_name, SpineTier tier);
SpineTier spine_get_tier(SpineState* sp, const char* module_name);
/* Setters act only on a recorded entry (an undefined
 * module rejects instead of being invented) and take
 * exactly 0/1, never coerced from any nonzero. */
int spine_set_enabled(SpineState* sp, const char* module_name, int enabled);
int spine_set_advisory_only(SpineState* sp, const char* module_name, int advisory_only);
const char* spine_tier_name(SpineTier tier);

/* Binary MSG_NOTIFY payload: producer-reported entry
 * appended exactly; nothing is classified, enabled, or
 * made advisory by message. The name is nonempty and
 * zero-padded, a duplicate name rejects, the tier is in
 * enum range, and the flags are exactly 0/1. */
typedef struct {
    char module_name[SPINE_MODULE_NAME_MAX]; /* nonempty, zero-padded */
    int32_t tier;                            /* SpineTier range */
    int32_t enabled;                         /* exactly 0/1 */
    int32_t advisory_only;                   /* exactly 0/1 */
} SpineReportMsg;

/* Real handler (dummy-handler tranche 35): MSG_NOTIFY
 * SpineReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int spine_handle_message(const Message* msg);

SpineState* spine_module_state(void);
Module* spine_module(void);

#endif
