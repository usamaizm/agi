#ifndef MODULE_COMMAND_H
#define MODULE_COMMAND_H

/*
 * module_command — the production request/response caller.
 *
 * Until now correlating a MSG_RESPONSE was every requester's own
 * job (docs/PROTOCOLS.md section 5) and no production code sent a
 * MSG_REQUEST at all: replying handlers (working_memory on main)
 * could only be exercised from tests. This is the one caller:
 * `agi modules command <module> [--timeout-ms <ms>] <payload...>`
 * sends one MSG_REQUEST from a dedicated reply port, pumps the
 * dispatch path, and awaits exactly one MSG_RESPONSE echoing the
 * request's correlation id from the target module's port.
 *
 * Honest outcomes, never fabricated:
 *   0  replied   — correlated reply copied into the result
 *   1  abstained — no correlated reply within the timeout (the
 *                  handler may not reply, may have rejected the
 *                  payload, or may not exist as a responder);
 *                  mismatched replies are counted and discarded,
 *                  never accepted as this command's answer
 *  -1  error     — invalid arguments, unknown module port, reply
 *                  port unavailable, or the send itself failed;
 *                  nothing was delivered as a command
 *
 * There is no retry: a timed-out command is reported, not resent,
 * because the handler may already have acted on it.
 */

#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define MODULE_COMMAND_DEFAULT_TIMEOUT_MS 1000L
#define MODULE_COMMAND_MAX_TIMEOUT_MS 60000L
#define MODULE_COMMAND_REPLY_PORT "module_command_reply"

/* Dispatch pump supplied by the caller: production passes
 * harness_pump_once (timers + mailbox dispatch); tests pass a
 * kernel_poll_once wrapper. Returns 0, or nonzero on shutdown. */
typedef int (*ModuleCommandPump)(void);

typedef struct {
    uintptr_t correlation_id; /* id sent in Message.user_data */
    int mismatched_replies;   /* replies discarded: wrong type,
                                 wrong sender, or wrong corr id */
    long elapsed_ms;          /* monotonic time spent awaiting */
    size_t reply_size;        /* valid only when return is 0 */
    char reply[MAX_MESSAGE_SIZE];
} ModuleCommandResult;

/* Send payload (NUL-terminated string, sent with its terminator,
 * the MSG_REQUEST convention in protocols.h) to module and await
 * its correlated reply for up to timeout_ms (0 = pump once and
 * check, never wait). See header comment for return values. */
int module_command_send(const char* module, const char* payload,
                        long timeout_ms, ModuleCommandPump pump,
                        ModuleCommandResult* result);

#endif
