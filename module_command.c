#include "module_command.h"

#include "clock.h"
#include "kernel.h"
#include "protocols.h"
#include <string.h>

/* Monotonic per-process correlation sequence; never 0 (0 is the
 * user_data of untagged traffic, so a reply echoing 0 could not
 * be told apart from noise). */
static uintptr_t next_correlation_id = 1;

/* Accept only this command's answer: a MSG_RESPONSE from the
 * target module's own port echoing the correlation id. Anything
 * else on the reply port is counted and discarded — a stale or
 * foreign reply must never masquerade as this command's result. */
static int accept_reply(const Message* msg, int target_port,
                        ModuleCommandResult* result) {
    if (msg->type == MSG_RESPONSE && msg->from_port == target_port &&
        msg->user_data == result->correlation_id) {
        result->reply_size = msg->size;
        memcpy(result->reply, msg->data, msg->size);
        return 1;
    }
    result->mismatched_replies++;
    return 0;
}

int module_command_send(const char* module, const char* payload,
                        long timeout_ms, ModuleCommandPump pump,
                        ModuleCommandResult* result) {
    if (!module || module[0] == '\0' || strlen(module) >= 32 ||
        !payload || payload[0] == '\0' ||
        strlen(payload) + 1 > MAX_MESSAGE_SIZE ||
        timeout_ms < 0 || timeout_ms > MODULE_COMMAND_MAX_TIMEOUT_MS ||
        !pump || !result) {
        return -1;
    }
    memset(result, 0, sizeof(*result));

    int target_port = kernel_get_port(module);
    if (target_port < 0) return -1;

    PortManager* pm = get_port_manager();
    /* One command in flight per process: if the reply port already
     * exists another caller owns it, and sharing it would mix
     * correlations. Fail closed instead. */
    int reply_port = port_create(pm, MODULE_COMMAND_REPLY_PORT);
    if (reply_port < 0) return -1;

    result->correlation_id = next_correlation_id++;
    if (next_correlation_id == 0) next_correlation_id = 1;

    int64_t started_ms = clock_now_ms();
    if (proto_request(reply_port, module, payload, strlen(payload) + 1,
                      result->correlation_id) != 0) {
        port_destroy(pm, reply_port);
        result->elapsed_ms = (long)clock_elapsed_ms(started_ms);
        return -1;
    }

    /* Await: pump dispatch (the handler runs there and its reply
     * lands on the reply port), drain, then block in bounded
     * slices so timer-fired or cross-thread replies are also
     * observed before the deadline. No slice busy-spins. */
    int replied = 0;
    for (;;) {
        if (pump() != 0) break; /* shutdown: abstain, do not hang */
        Message msg;
        while (port_receive(pm, reply_port, &msg) == 0) {
            if (accept_reply(&msg, target_port, result)) {
                replied = 1;
                break;
            }
        }
        if (replied) break;
        long remaining = timeout_ms - (long)clock_elapsed_ms(started_ms);
        if (remaining <= 0) break;
        long slice = remaining < 10 ? remaining : 10;
        if (port_wait(pm, reply_port, &msg, slice) == 0 &&
            accept_reply(&msg, target_port, result)) {
            replied = 1;
            break;
        }
    }

    result->elapsed_ms = (long)clock_elapsed_ms(started_ms);
    port_destroy(pm, reply_port);
    return replied ? 0 : 1;
}
