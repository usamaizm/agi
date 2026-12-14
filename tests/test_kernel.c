#include "kernel.h"
#include "reactor.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int handled_messages = 0;
static int autonomous_runs = 0;
static int replacement_messages = 0;
static int replacement_runs = 0;
static int unhandled_autonomous_runs = 0;
static int mixed_autonomous_runs = 0;
static int shutdown_drain_handled = 0;
static int shutdown_other_handled = 0;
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

static int handle_shutdown_drain(const Message* message) {
    (void)message;
    shutdown_drain_handled++;
    if (shutdown_drain_handled == 1) kernel_request_shutdown();
    return 0;
}

static int handle_shutdown_other(const Message* message) {
    (void)message;
    shutdown_other_handled++;
    return 0;
}

static int handle_mixed_message(const Message* message) {
    return message && message->type == MSG_REQUEST ? 0 : -1;
}

static void run_mixed(void* state) {
    (void)state;
    mixed_autonomous_runs++;
}

static int handle_message(const Message* message) {
    assert(message != NULL);
    assert(message->type == MSG_REQUEST);
    assert(message->size == sizeof("hello"));
    assert(strcmp(message->data, "hello") == 0);
    handled_messages++;
    return 0;
}

static int handle_replacement_message(const Message* message) {
    assert(message != NULL);
    assert(message->type == MSG_REQUEST);
    assert(message->size == sizeof("replace"));
    assert(strcmp(message->data, "replace") == 0);
    replacement_messages++;
    return 0;
}

static void run_replacement(void* state) {
    assert(state == &replacement_runs);
    replacement_runs++;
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

    /* Swap an implementation without changing its port or dropping queued
     * work. Callers must do this while the reactor is quiescent. */
    int receiver_port = kernel_get_port("receiver");
    KernelModule replacement = {0};
    replacement.handle_message = handle_replacement_message;
    replacement.run_autonomous = run_replacement;
    replacement.state = &replacement_runs;
    assert(kernel_send(-1, "receiver", "replace", sizeof("replace"),
                       MSG_REQUEST) == 0);
    replacement.priority = 1;
    assert(kernel_replace_module("receiver", &replacement) == -1);
    replacement.priority = 0;
    assert(kernel_replace_module("missing", &replacement) == -1);
    assert(kernel_replace_module("receiver", &replacement) == 0);
    assert(kernel_get_port("receiver") == receiver_port);
    assert(kernel_module_count() == 1);
    assert(kernel_poll_once(0) == 0);
    assert(handled_messages == 2);
    assert(replacement_messages == 1);
    assert(replacement_runs == 1);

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

    /* A failed message must not poison a valid activation in the same drain. */
    KernelModule mixed = {0};
    mixed.handle_message = handle_mixed_message;
    mixed.run_autonomous = run_mixed;
    assert(kernel_register_module("mixed_batch", &mixed) >= 0);
    assert(kernel_send(-1, "mixed_batch", "bad", sizeof("bad"), MSG_ERROR) == 0);
    assert(kernel_send(-1, "mixed_batch", "good", sizeof("good"), MSG_REQUEST) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(mixed_autonomous_runs == 1);
    assert(kernel_unregister_module("mixed_batch") == 0);

    /* An invalid-only drain remains a failure and does not activate work. */
    KernelModule invalid_only = {0};
    invalid_only.handle_message = handle_mixed_message;
    invalid_only.run_autonomous = run_mixed;
    assert(kernel_register_module("invalid_only", &invalid_only) >= 0);
    assert(kernel_send(-1, "invalid_only", "bad", sizeof("bad"), MSG_ERROR) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(mixed_autonomous_runs == 1);
    assert(kernel_unregister_module("invalid_only") == 0);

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

    /* Signal shutdown finishes the active mailbox drain and drops other work. */
    KernelModule drain = {0}, other = {0};
    drain.handle_message = handle_shutdown_drain;
    drain.priority = 100;
    other.handle_message = handle_shutdown_other;
    assert(kernel_register_module("shutdown_drain", &drain) >= 0);
    assert(kernel_register_module("shutdown_other", &other) >= 0);
    assert(kernel_send(-1, "shutdown_drain", "one", sizeof("one"), MSG_NOTIFY) == 0);
    assert(kernel_send(-1, "shutdown_drain", "two", sizeof("two"), MSG_NOTIFY) == 0);
    assert(kernel_send(-1, "shutdown_other", "drop", sizeof("drop"), MSG_NOTIFY) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(shutdown_drain_handled == 2);
    assert(shutdown_other_handled == 0);

    /* Reinitialization must release the old port wait handles and reset state. */
    assert(kernel_init() == 0);
    assert(kernel_module_count() == 0);
    kernel_shutdown();
    return 0;
}
