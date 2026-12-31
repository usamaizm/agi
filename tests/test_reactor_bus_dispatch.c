/*
 * test_reactor_bus_dispatch.c — bus frames flow through the
 * reactor/kernel loop, not only through manual dispatch or the
 * harness pump.
 *
 * Pins: kernel_poll_once arbitrates queued frames into receiver
 * mailboxes each causal round (a handler's reply frame is delivered
 * in the same poll), reactor_loop delivers a frame published while
 * it is blocked (publish wakes it), clearing the dispatch hook
 * leaves frames queued for manual dispatch, and no frame is
 * delivered twice.
 */

#include "kernel.h"
#include "node_bus.h"
#include "reactor.h"
#include "timer.h"
#include "clock.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int received;
    uint32_t last_id;
    int reply_armed; /* publish one reply frame on first receipt */
} Recorder;

static int record_handler(const NodeBusFrame* frame, void* state) {
    Recorder* rec = (Recorder*)state;
    rec->received++;
    rec->last_id = frame->id;
    if (rec->reply_armed) {
        rec->reply_armed = 0;
        /* A frame published by a handler mid-drain must arbitrate
         * in a later causal round of the same kernel poll. */
        assert(node_bus_publish("dispatch_rx", 0x200, "reply", 6) ==
               NODE_BUS_OK);
    }
    return 0;
}

static NodeBusDescriptor descriptor(const char* name,
                                    const uint32_t* tx, size_t tx_count,
                                    const uint32_t* rx, size_t rx_count,
                                    Recorder* rec) {
    NodeBusDescriptor desc = {0};
    desc.name = name;
    desc.version_major = NODE_BUS_PROTOCOL_MAJOR;
    desc.version_minor = NODE_BUS_PROTOCOL_MINOR;
    desc.tx_ids = tx;
    desc.tx_count = tx_count;
    desc.rx_ids = rx;
    desc.rx_count = rx_count;
    desc.transport = NODE_BUS_TRANSPORT_IN_PROCESS;
    desc.handler = rec ? record_handler : NULL;
    desc.state = rec;
    return desc;
}

static void* loop_thread(void* arg) {
    (void)arg;
    reactor_loop();
    return NULL;
}

static int wait_received(const Recorder* rec, int target, int64_t ms) {
    int64_t start = clock_now_ms();
    while (clock_now_ms() - start < ms) {
        if (rec->received >= target) return 1;
    }
    return rec->received >= target;
}

int main(void) {
    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    timer_init(timer_module_state());
    node_bus_init();

    Recorder tx_rec = {0};
    Recorder rx_rec = {0};
    static const uint32_t tx_ids[] = {0x100};
    static const uint32_t tx_rx[] = {0x200};
    static const uint32_t rx_tx[] = {0x200};
    static const uint32_t rx_ids[] = {0x100};
    NodeBusDescriptor tx = descriptor("dispatch_tx", tx_ids, 1,
                                      tx_rx, 1, &tx_rec);
    NodeBusDescriptor rx = descriptor("dispatch_rx", rx_tx, 1,
                                      rx_ids, 1, &rx_rec);
    assert(node_bus_register(&tx) == NODE_BUS_OK);
    assert(node_bus_register(&rx) == NODE_BUS_OK);

    /* 1. One kernel poll arbitrates, delivers, and handles a queued
     * frame — no manual node_bus_dispatch_* call. */
    assert(node_bus_publish("dispatch_tx", 0x100, "ping", 5) == NODE_BUS_OK);
    assert(node_bus_pending_count() == 1);
    assert(rx_rec.received == 0);
    assert(kernel_poll_once(0) == 0);
    assert(rx_rec.received == 1);
    assert(rx_rec.last_id == 0x100);
    assert(node_bus_pending_count() == 0);
    assert(kernel_get_stats()->bus_frames_dispatched == 1);

    /* No double delivery on the next poll. */
    assert(kernel_poll_once(0) == 0);
    assert(rx_rec.received == 1);
    assert(kernel_get_stats()->bus_frames_dispatched == 1);

    /* 2. A reply published by the handler during the drain is
     * arbitrated and handled in the same poll (causal rounds). */
    rx_rec.reply_armed = 1;
    assert(node_bus_publish("dispatch_tx", 0x100, "ping", 5) == NODE_BUS_OK);
    assert(kernel_poll_once(0) == 0);
    assert(rx_rec.received == 2);
    assert(tx_rec.received == 1);
    assert(tx_rec.last_id == 0x200);
    assert(node_bus_pending_count() == 0);
    assert(kernel_get_stats()->bus_frames_dispatched == 3);

    /* 3. Clearing the hook leaves frames queued (manual dispatch
     * still works); the kernel never invents delivery on its own. */
    assert(node_bus_publish("dispatch_tx", 0x100, "held", 5) == NODE_BUS_OK);
    kernel_set_bus_dispatch_hook(NULL);
    assert(kernel_poll_once(0) == 0);
    assert(rx_rec.received == 2);
    assert(node_bus_pending_count() == 1);
    assert(node_bus_dispatch_all(4) == 1); /* manual path unchanged */
    assert(kernel_poll_once(0) == 0);
    assert(rx_rec.received == 3);
    assert(node_bus_pending_count() == 0);

    /* 4. The blocking reactor loop delivers a frame published while
     * it is blocked: publish wakes it, the poll arbitrates. */
    pthread_t th;
    assert(pthread_create(&th, NULL, loop_thread, NULL) == 0);
    assert(wait_received(&rx_rec, 3, 100)); /* let the loop block */
    int64_t t0 = clock_now_ms();
    assert(node_bus_publish("dispatch_tx", 0x100, "wake", 5) == NODE_BUS_OK);
    assert(wait_received(&rx_rec, 4, 2000));
    int64_t elapsed = clock_now_ms() - t0;
    assert(elapsed < 2000);
    assert(node_bus_pending_count() == 0);
    reactor_request_stop();
    assert(pthread_join(th, NULL) == 0);

    kernel_shutdown();
    printf("test_reactor_bus_dispatch: OK\n");
    return 0;
}
