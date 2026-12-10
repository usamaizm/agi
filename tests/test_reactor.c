#include "reactor.h"
#include "kernel.h"
#include "timer.h"
#include "clock.h"
#include "port.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static int handled = 0;
static int restart_calls = 0;

static int reject_handler(const Message* msg) {
    (void)msg;
    return -1;
}

static int failed_restart(const char* name) {
    (void)name;
    return -1;
}

static int test_handler(const Message* msg) {
    (void)msg;
    handled++;
    return 0;
}

static void test_run(void* state) {
    (void)state;
}

static int test_restart(const char* name) {
    (void)name;
    restart_calls++;
    return 0;
}

static void* loop_thread(void* arg) {
    (void)arg;
    reactor_loop();
    return NULL;
}

static void busy_wait_ms(int64_t ms) {
    int64_t start = clock_now_ms();
    while (clock_now_ms() - start < ms) { }
}

int main(void) {
    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    timer_init(timer_module_state());

    KernelModule mod = {0};
    mod.handle_message = test_handler;
    mod.run_autonomous = test_run;
    mod.state = NULL;
    int port = kernel_register_module("reactor_test_mod", &mod);
    assert(port >= 0);

    /* idle reactor: ~0 wakeups while nothing happens */
    pthread_t th;
    assert(pthread_create(&th, NULL, loop_thread, NULL) == 0);
    busy_wait_ms(300);
    const KernelStats* st = kernel_get_stats();
    assert(st->total_wakeups <= 3);   /* initial iteration(s), then blocked */

    /* a sent message is dispatched promptly */
    assert(kernel_send(port, "reactor_test_mod", "hi", 3, MSG_NOTIFY) == 0);
    busy_wait_ms(100);
    assert(handled == 1);

    reactor_request_stop();
    assert(pthread_join(th, NULL) == 0);

    /* An explicit one-shot deadline wakes a blocked reactor; there is
     * no recurring heartbeat or periodic sweep. */
    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    timer_init(timer_module_state());
    KernelModule mod2 = {0};
    mod2.handle_message = test_handler;
    mod2.run_autonomous = test_run;
    int timer_port = kernel_register_module("reactor_test_mod", &mod2);
    assert(timer_port >= 0);
    assert(timer_set(50, timer_port, "deadline", sizeof("deadline")) > 0);
    int64_t t0 = clock_now_ms();
    reactor_loop_n(1);
    assert(kernel_poll_once(0) == 0); /* deliver the timer event queued at the deadline */
    int64_t elapsed = clock_now_ms() - t0;
    assert(handled == 2);
    assert(elapsed >= 30);
    assert(elapsed < 5000);

    assert(pthread_create(&th, NULL, loop_thread, NULL) == 0);
    busy_wait_ms(50);
    kernel_shutdown();
    assert(pthread_join(th, NULL) == 0);   /* shutdown posts an explicit wake */

    /* supervision: consecutive failures -> restart -> escalation */
    reactor_set_restart_hook(test_restart);
    reactor_set_failure_threshold("reactor_test_mod", 2);
    reactor_note_handler_result("reactor_test_mod", -1);
    assert(restart_calls == 0);
    reactor_note_handler_result("reactor_test_mod", -1);
    assert(restart_calls == 1);
    const SupervisedModule* sup = reactor_supervision_for("reactor_test_mod");
    assert(sup && sup->restarts == 1 && sup->disabled == 0);

    /* a success resets the consecutive-failure counter */
    reactor_note_handler_result("reactor_test_mod", -1);
    reactor_note_handler_result("reactor_test_mod", 0);
    reactor_note_handler_result("reactor_test_mod", -1);
    assert(restart_calls == 1);

    /* exhausting restarts escalates: module unregistered */
    for (int i = 0; i < 10; i++) reactor_note_handler_result("reactor_test_mod", -1);
    sup = reactor_supervision_for("reactor_test_mod");
    assert(sup && sup->disabled == 1);
    assert(kernel_get_port("reactor_test_mod") < 0);

    /* A failed logical restart disables the module instead of leaving it
     * active with an unverified handler/runtime state. */
    assert(kernel_init() == 0);
    reactor_set_restart_hook(failed_restart);
    reactor_set_failure_threshold("restart_fail_mod", 1);
    KernelModule failed = {0};
    failed.handle_message = reject_handler;
    assert(kernel_register_module("restart_fail_mod", &failed) >= 0);
    assert(kernel_send(-1, "restart_fail_mod", "bad", sizeof("bad"), MSG_ERROR) == 0);
    assert(kernel_poll_once(0) == 0);
    sup = reactor_supervision_for("restart_fail_mod");
    assert(sup && sup->disabled == 1);
    assert(kernel_get_port("restart_fail_mod") < 0);

    kernel_shutdown();
    printf("test_reactor: OK\n");
    return 0;
}
