#include "kernel.h"
#include "reactor.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int handled_messages = 0;
static int autonomous_runs = 0;
static int unhandled_autonomous_runs = 0;
static int dispatch_order[2];
static int dispatch_order_count = 0;

static void run_unhandled(void* state) {
    (void)state;
    unhandled_autonomous_runs++;
}

static void run_autonomous(void* state) {
    (void)state;
    autonomous_runs++;
}

static int handle_low_priority(const Message* message) {
    (void)message;
    dispatch_order[dispatch_order_count++] = 1;
    return 0;
}

static int handle_high_priority(const Message* message) {
    (void)message;
    dispatch_order[dispatch_order_count++] = 2;
    return 0;
}

static int handle_message(const Message* message) {
    assert(message != NULL);
    assert(message->type == MSG_REQUEST);
    assert(message->size == sizeof("hello"));
    assert(strcmp(message->data, "hello") == 0);
    handled_messages++;
    return 0;
}

int main(void) {
    reactor_init(reactor_module_state());
    assert(kernel_init() == 0);

    KernelModule module = {0};
    module.handle_message = handle_message;
    module.run_autonomous = run_autonomous;
    assert(kernel_register_module("receiver", &module) >= 0);
    assert(kernel_register_module("receiver", &module) == -1);

    assert(kernel_send(-1, "receiver", "hello", sizeof("hello"), MSG_REQUEST) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(handled_messages == 1);
    assert(autonomous_runs == 1);
    assert(kernel_poll_once(0) == 0); /* idle polls do not run event-driven work */
    assert(autonomous_runs == 1);
    assert(kernel_wake_module("receiver") == 0);
    assert(kernel_poll_once(0) == 0);
    assert(autonomous_runs == 2);

    assert(kernel_unregister_module("receiver") == 0);
    assert(kernel_module_count() == 0);
    assert(kernel_get_port("receiver") == -1);
    assert(kernel_unregister_module("receiver") == -1);
    assert(kernel_register_module("receiver", &module) >= 0);
    assert(kernel_module_count() == 1);
    assert(kernel_send(-1, "receiver", "hello", sizeof("hello"), MSG_REQUEST) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(handled_messages == 2);
    assert(autonomous_runs == 3);

    /* A rejected or unhandled data message must not trigger autonomous work.
     * Explicit MSG_NONE wakeups remain a supported control path. */
    KernelModule unhandled = {0};
    unhandled.run_autonomous = run_unhandled;
    assert(kernel_register_module("unhandled", &unhandled) >= 0);
    assert(kernel_send(-1, "unhandled", "payload", sizeof("payload"), MSG_REQUEST) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(unhandled_autonomous_runs == 0);
    assert(kernel_wake_module("unhandled") == 0);
    assert(kernel_poll_once(0) == 0);
    assert(unhandled_autonomous_runs == 1);
    assert(kernel_unregister_module("unhandled") == 0);

    /* Adaptive arbitration must choose module priority, not registry order. */
    KernelModule low = {0}, high = {0};
    low.handle_message = handle_low_priority;
    high.handle_message = handle_high_priority;
    high.priority = 10;
    assert(kernel_register_module("low_priority", &low) >= 0);
    assert(kernel_register_module("high_priority", &high) >= 0);
    assert(kernel_send(-1, "low_priority", "l", 2, MSG_NOTIFY) == 0);
    assert(kernel_send(-1, "high_priority", "h", 2, MSG_NOTIFY) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(dispatch_order_count == 2);
    assert(dispatch_order[0] == 2 && dispatch_order[1] == 1);
    assert(kernel_unregister_module("low_priority") == 0);
    assert(kernel_unregister_module("high_priority") == 0);

    for (int i = 0; i < 280; i++) {
        char name[32];
        snprintf(name, sizeof(name), "inventory_%03d", i);
        assert(kernel_register_module(name, &module) >= 0);
    }

    assert(kernel_module_count() == 281);
    assert(strcmp(kernel_module_name(280), "inventory_279") == 0);
    assert(kernel_module_name(281) == NULL);

    /* Reinitialization must release the old port wait handles and reset state. */
    assert(kernel_init() == 0);
    assert(kernel_module_count() == 0);
    kernel_shutdown();
    return 0;
}
