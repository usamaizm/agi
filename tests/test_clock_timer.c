#include "clock.h"
#include "timer.h"
#include "port.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

static void busy_wait_ms(int64_t ms) {
    int64_t start = clock_now_ms();
    while (clock_now_ms() - start < ms) { }
}

int main(void) {
    /* The public clock API must remain 64-bit on LLP64 Windows as well as LP64 POSIX. */
    assert(sizeof(clock_now_ms()) == sizeof(int64_t));
    assert(sizeof(clock_now_us()) == sizeof(int64_t));
    assert(sizeof(clock_now_ns()) == sizeof(int64_t));
    int64_t ns_prev = clock_now_ns();
    assert(clock_now_ns() >= ns_prev);

    /* clock: monotonic non-decreasing across 10,000 calls */
    int64_t prev = clock_now_ms();
    for (int i = 0; i < 10000; i++) {
        int64_t now = clock_now_ms();
        assert(now >= prev);
        prev = now;
    }
    int64_t t0 = clock_now_ms();
    busy_wait_ms(20);
    assert(clock_elapsed_ms(t0) >= 20);
    assert(clock_now_us() >= (clock_now_ms() - 1) * 1000);
    assert(clock_is_monotonic() == 1);

    /* timer: one-shot MSG_TIMER delivery */
    PortManager* pm = get_port_manager();
    port_manager_init(pm);
    int port = port_create(pm, "test_timer_target");
    assert(port >= 0);
    timer_init(timer_module_state());
    assert(timer_next_deadline_ms() == -1);
    assert(timer_active_count() == 0);

    int id = timer_set(30, port, "ping", 5);
    assert(timer_active_count() == 1);
    assert(id > 0);
    int64_t rem = timer_next_deadline_ms();
    assert(rem >= 0 && rem <= 30);
    timer_fire_due();
    assert(port_available(pm, port) == 0);   /* not due yet */
    busy_wait_ms(40);
    timer_fire_due();
    assert(port_available(pm, port) == 1);
    Message msg;
    assert(port_receive(pm, port, &msg) == 0);
    assert(msg.type == MSG_TIMER);
    assert(msg.timestamp > (time_t)0);
    assert(msg.ts_ns > INT64_C(0));
    assert(msg.size == 5 && memcmp(msg.data, "ping", 5) == 0);
    assert(timer_next_deadline_ms() == -1);  /* one-shot consumed */

    /* cancel */
    int id2 = timer_set(1000, port, NULL, 0);
    assert(id2 > 0);
    assert(timer_cancel(id2) == AGI_OK);
    assert(timer_cancel(id2) == AGI_ERR_NOT_FOUND);
    assert(timer_next_deadline_ms() == -1);

    /* periodic: next deadline is previous deadline + interval,
     * not fire time + interval (no drift accumulation) */
    int pid = timer_set_periodic(30, port, "tick", 5);
    assert(pid > 0);
    busy_wait_ms(45);            /* fire ~15 ms late */
    timer_fire_due();
    assert(port_available(pm, port) == 1);
    int64_t rem2 = timer_next_deadline_ms();
    assert(rem2 >= 0 && rem2 <= 25);   /* ~15 left, NOT ~30 */
    assert(timer_cancel(pid) == AGI_OK);

    /* Wide timer arguments must not narrow to 32-bit long on Windows. */
    int64_t wide_delay_ms = INT64_C(5000000000);
    int wide_id = timer_set(wide_delay_ms, port, NULL, 0);
    assert(wide_id > 0);
    long wide_remaining = timer_next_deadline_ms();
    if (LONG_MAX < INT64_C(5000000000)) {
        assert(wide_remaining == LONG_MAX);
    } else {
        assert(wide_remaining > INT64_C(4000000000));
    }
    assert(timer_cancel(wide_id) == AGI_OK);

    int wide_periodic_id = timer_set_periodic(wide_delay_ms, port, NULL, 0);
    assert(wide_periodic_id > 0);
    wide_remaining = timer_next_deadline_ms();
    if (LONG_MAX < INT64_C(5000000000)) {
        assert(wide_remaining == LONG_MAX);
    } else {
        assert(wide_remaining > INT64_C(4000000000));
    }
    assert(timer_cancel(wide_periodic_id) == AGI_OK);

    /* invalid arguments */
    assert(timer_set(-1, port, NULL, 0) == 0);
    assert(timer_set(10, -1, NULL, 0) == 0);
    assert(timer_set_periodic(0, port, NULL, 0) == 0);

    port_manager_destroy(pm);
    printf("test_clock_timer: OK\n");
    return 0;
}
