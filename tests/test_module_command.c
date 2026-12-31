#include "module_command.h"

#include "kernel.h"
#include "protocols.h"
#include "router.h"
#include "working_memory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Production command caller: MSG_REQUEST out, correlated
 * MSG_RESPONSE back, timeout abstains. working_memory is the
 * real replying handler on main; the two fake modules pin the
 * silent (abstain) and mismatched-reply paths. */

static int pump(void) {
    return kernel_poll_once(0);
}

static int silent_handler(const Message* msg) {
    (void)msg;
    return 0; /* accepts, never replies */
}

static int mismatched_handler(const Message* msg) {
    if (msg->type != MSG_REQUEST) return 0;
    int self = port_find(get_port_manager(), "mismatched");
    /* Wrong correlation id first: must be counted and discarded,
     * never accepted as the answer. */
    Message wrong = *msg;
    wrong.user_data = msg->user_data + 1000;
    proto_respond(self, &wrong, "wrong", sizeof("wrong"));
    proto_respond(self, msg, "right", sizeof("right"));
    return 0;
}

static int register_fake(const char* name,
                         int (*handler)(const Message*)) {
    KernelModule mod = {0};
    mod.handle_message = handler;
    return kernel_register_module(name, &mod);
}

int main(void) {
    assert(kernel_init() == 0);
    router_init(router_module_state());
    working_memory_init(working_memory_module_state());

    KernelModule wm_mod = {0};
    wm_mod.handle_message = working_memory_handle_message;
    assert(kernel_register_module("working_memory", &wm_mod) >= 0);
    assert(register_fake("silent", silent_handler) >= 0);
    assert(register_fake("mismatched", mismatched_handler) >= 0);

    ModuleCommandResult result;

    /* Correlated reply from the real handler. */
    assert(module_command_send("working_memory", "focus-topic", 1000,
                               pump, &result) == 0);
    assert(result.correlation_id != 0);
    assert(result.mismatched_replies == 0);
    assert(result.reply_size == sizeof("focus-topic"));
    assert(strcmp(result.reply, "focus-topic") == 0);
    uintptr_t first_corr = result.correlation_id;

    /* Correlation ids advance; a second command is a new request. */
    assert(module_command_send("working_memory", "second-topic", 1000,
                               pump, &result) == 0);
    assert(result.correlation_id != first_corr);
    assert(strcmp(result.reply, "second-topic") == 0);

    /* Mismatched reply discarded, correct one accepted. */
    assert(module_command_send("mismatched", "ping", 1000,
                               pump, &result) == 0);
    assert(result.mismatched_replies == 1);
    assert(strcmp(result.reply, "right") == 0);

    /* Silent handler: timeout abstains, no answer invented. */
    assert(module_command_send("silent", "ping", 50,
                               pump, &result) == 1);
    assert(result.mismatched_replies == 0);
    assert(result.elapsed_ms >= 40);

    /* Zero timeout still pumps once, then abstains without waiting. */
    assert(module_command_send("silent", "ping", 0,
                               pump, &result) == 1);
    assert(module_command_send("working_memory", "instant", 0,
                               pump, &result) == 0);
    assert(strcmp(result.reply, "instant") == 0);

    /* Fail closed: unknown module and invalid arguments send nothing. */
    assert(module_command_send("no_such_module", "ping", 10,
                               pump, &result) == -1);
    assert(module_command_send(NULL, "ping", 10, pump, &result) == -1);
    assert(module_command_send("silent", "", 10, pump, &result) == -1);
    assert(module_command_send("silent", "ping", -1, pump, &result) == -1);
    assert(module_command_send("silent", "ping",
                               MODULE_COMMAND_MAX_TIMEOUT_MS + 1,
                               pump, &result) == -1);
    assert(module_command_send("silent", "ping", 10, NULL, &result) == -1);
    assert(module_command_send("silent", "ping", 10, pump, NULL) == -1);

    /* Reply port is released after every call, abstains included. */
    assert(port_find(get_port_manager(),
                     MODULE_COMMAND_REPLY_PORT) < 0);

    printf("test_module_command: OK\n");
    return 0;
}
