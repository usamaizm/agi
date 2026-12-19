#ifndef DEPENDENCY_H
#define DEPENDENCY_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define DEPENDENCY_NAME_MAX 64
#define DEPENDENCY_REASON_MAX 96

typedef struct {
    char source[DEPENDENCY_NAME_MAX];
    char target[DEPENDENCY_NAME_MAX];
    char reason[DEPENDENCY_REASON_MAX];
    int required;
    int satisfied;
} DependencyDescriptor;

typedef struct {
    DependencyDescriptor current;
    int initialized;
} DependencyState;

void dependency_init(void* state);
void dependency_run(void* state);
void dependency_cleanup(void* state);

/* Records exactly: an empty/over-long source or target, or
 * an over-long reason, is a no-op (never truncated into a
 * collision); an empty reason is unreported. The
 * required/satisfied flags reset instead of carrying over
 * stale or being invented: defining a dependency neither
 * requires nor satisfies it. */
void dependency_define(DependencyState* ds, const char* source, const char* target, const char* reason);
/* Exactly 0/1 on a defined dependency; never coerced. */
void dependency_set_required(DependencyState* ds, int required);
void dependency_set_satisfied(DependencyState* ds, int satisfied);
const DependencyDescriptor* dependency_descriptor(DependencyState* ds);

/* Binary MSG_NOTIFY payload for dependency_handle_message
 * and dependencies_handle_message: one producer-reported
 * dependency descriptor, recorded exactly; requirement and
 * satisfaction are the producer's assertions only. */
typedef struct {
    char source[DEPENDENCY_NAME_MAX]; /* nonempty, zero-padded */
    char target[DEPENDENCY_NAME_MAX]; /* nonempty, zero-padded */
    char reason[DEPENDENCY_REASON_MAX]; /* may be empty, zero-padded */
    int32_t required;                   /* exactly 0/1 */
    int32_t satisfied;                  /* exactly 0/1 */
} DependencyReportMsg;

/* Real handler (dummy-handler tranche 23): MSG_NOTIFY
 * DependencyReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int dependency_handle_message(const Message* msg);

DependencyState* dependency_module_state(void);
Module* dependency_module(void);

#endif
