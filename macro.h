#ifndef MACRO_H
#define MACRO_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    char name[64];
    char params[256];
    char body[512];
    int expansion_count;
    int is_defined;
} MacroState;

/* Records exactly: an empty/over-long name, over-long
 * params, or an over-long body is a no-op (never truncated
 * into a collision); NULL params records empty (object-like)
 * and an empty body is a real definition. Redefinition
 * resets expansion_count instead of carrying it stale. */
void macro_define(MacroState* ms, const char* name, const char* params, const char* body);
/* Expands the body verbatim (no parameter substitution
 * exists) only when the whole body fits out; a too-small
 * buffer is left untouched and uncounted, never truncated.
 * args is accepted for signature compatibility and unused. */
void macro_expand(MacroState* ms, const char* args, char* out, int max_out);
void macro_undef(MacroState* ms);

void macro_init(void* state);
void macro_run(void* state);
void macro_cleanup(void* state);

/* Binary MSG_NOTIFY payload for macro_handle_message and
 * macros_handle_message: one producer-reported macro
 * descriptor, recorded exactly; nothing is expanded by
 * message. Text fields are bounded so the payload fits
 * MAX_MESSAGE_SIZE; longer text remains recordable via
 * the explicit API. */
typedef struct {
    char name[48];            /* nonempty when defined, zero-padded */
    char params[64];          /* may be empty, zero-padded */
    char body[128];           /* may be empty, zero-padded */
    int32_t expansion_count;  /* >= 0, as reported */
    int32_t is_defined;       /* exactly 0/1 */
} MacroReportMsg;

/* Real handler (dummy-handler tranche 25): MSG_NOTIFY
 * MacroReportMsg records the producer-reported descriptor
 * exactly and expands nothing. Unknown types and malformed
 * payloads reject (-1) with state untouched. */

#define MACRO_CMD_MAGIC 0x4d413131u
typedef enum { MACRO_CMD_DEFINE=1, MACRO_CMD_EXPAND=2, MACRO_CMD_UNDEF=3, MACRO_CMD_QUERY=4 } MacroCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[48]; char params[64]; char body[128]; } MacroCmdMsg;
/* Tranche 7: MSG_REQUEST define/expand(counted)/undef/query. */
int macro_handle_message(const Message* msg);

MacroState* macro_module_state(void);
Module* macro_module(void);

#endif
