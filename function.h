#ifndef FUNCTION_H
#define FUNCTION_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define FUNCTION_NAME_MAX 64
#define FUNCTION_SIGNATURE_MAX 128
#define FUNCTION_MODULE_MAX 32

typedef struct {
    char name[FUNCTION_NAME_MAX];
    char signature[FUNCTION_SIGNATURE_MAX];
    char module_name[FUNCTION_MODULE_MAX];
    int parameter_count;
    int risk_level;
    int callable;
} FunctionDescriptor;

typedef struct {
    FunctionDescriptor current;
    int initialized;
} FunctionState;

void function_init(void* state);
void function_run(void* state);
void function_cleanup(void* state);

/* Records exactly: an empty/over-long name, signature, or
 * module name, or a negative parameter count, is a no-op
 * (never truncated into a collision). Risk level and the
 * callable flag reset instead of carrying over stale, and
 * defining invents no callability. */
void function_define(FunctionState* fs, const char* name, const char* signature, const char* module_name, int parameter_count);
/* Exact non-negative risk on a defined function; anything
 * else is a no-op. */
void function_set_risk(FunctionState* fs, int risk_level);
/* Exactly 0/1 on a defined function; never coerced. */
void function_set_callable(FunctionState* fs, int callable);
const FunctionDescriptor* function_descriptor(FunctionState* fs);

/* Binary MSG_NOTIFY payload for function_handle_message
 * and functions_handle_message: one producer-reported
 * function descriptor, recorded exactly; callability is
 * the producer's assertion only, and nothing is called. */
typedef struct {
    char name[FUNCTION_NAME_MAX];           /* nonempty, zero-padded */
    char signature[FUNCTION_SIGNATURE_MAX]; /* nonempty, zero-padded */
    char module_name[FUNCTION_MODULE_MAX];  /* nonempty, zero-padded */
    int32_t parameter_count;                /* >= 0 */
    int32_t risk_level;                     /* >= 0 */
    int32_t callable;                       /* exactly 0/1 */
} FunctionReportMsg;

/* Real handler (dummy-handler tranche 20): MSG_NOTIFY
 * FunctionReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int function_handle_message(const Message* msg);

FunctionState* function_module_state(void);
Module* function_module(void);

#endif
