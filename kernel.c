/*
 * kernel.c — module registry, scheduler arbitration, and the poll loop.
 *
 * Registers modules on ports, submits ready mailboxes to the
 * scheduler as work, and runs kernel_poll_once(): bounded causal
 * dispatch rounds, then a bounded wait on shutdown flags only.
 * There is no periodic module sweep. See docs/NERVOUS_SYSTEM.md.
 */

#include "kernel.h"
#include "clock.h"
#include "init.h"
#include "reactor.h"
#include "router.h"
#include "logging.h"
#include "scheduler.h"
#include <stdio.h>
#include <string.h>
#include "memory_safety.h"
#include <time.h>
#include <signal.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define MAX_MODULES MAX_PORTS

typedef struct {
    char name[32];
    int port;
    KernelModule module;
    int active;
} RegisteredModule;

static RegisteredModule registered_modules[MAX_MODULES];
static int module_count = 0;
static int64_t kernel_started_ms = 0;
static volatile sig_atomic_t shutdown_requested = 0;
static KernelStats stats = {0};
static SchedulerState kernel_scheduler;
static uint64_t next_work_id = 1;
static KernelBusDispatchFn bus_dispatch_hook = NULL;

/* Frames dispatched per causal round. Matches the node bus pending
 * cap, so one round can drain a full arbitration queue; frames a
 * handler publishes during the drain arbitrate in the next round. */
#define KERNEL_BUS_FRAMES_PER_ROUND 64

static int kernel_router_hook(int from_port, int to_port, MessageType type,
                              const char* remote_source);

int kernel_init(void) {
    /* One fabric: the kernel polls the same PortManager that
     * sensors/timer/accumulators send on via get_port_manager().
     * (Previously the kernel kept a private manager and every
     * production send went to an uninitialized one — issue #12.) */
    port_manager_destroy(get_port_manager());
    port_manager_init(get_port_manager());
    if (!get_port_manager()->global_wait_handle) return -1;
    port_set_send_hook(get_port_manager(), kernel_router_hook);
    module_count = 0;
    kernel_started_ms = clock_now_ms();
    shutdown_requested = 0;
    memset(&stats, 0, sizeof(stats));
    scheduler_init(&kernel_scheduler);
    next_work_id = 1;
    bus_dispatch_hook = NULL;
    return 0;
}

void kernel_set_bus_dispatch_hook(KernelBusDispatchFn fn) {
    bus_dispatch_hook = fn;
}

int kernel_register_module(const char* name, KernelModule* mod) {
    if (!name || !mod || name[0] == '\0' || strlen(name) >= sizeof(registered_modules[0].name)) return -1;

    int slot = -1;
    for (int i = 0; i < module_count; ++i) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) return -1;
        if (slot < 0 && !registered_modules[i].active) slot = i;
    }
    if (slot < 0) {
        if (module_count >= MAX_MODULES) return -1;
        slot = module_count;
    }

    int port = port_create(get_port_manager(), name);
    if (port < 0) return -1;
    if (scheduler_register_capability(&kernel_scheduler, name, mod->priority) != 0) {
        port_destroy(get_port_manager(), port);
        return -1;
    }

    RegisteredModule* entry = &registered_modules[slot];
    strncpy(entry->name, name, sizeof(entry->name) - 1);
    entry->name[sizeof(entry->name) - 1] = '\0';
    entry->port = port;
    entry->module = *mod;
    entry->active = 1;
    entry->module.self_port = port;

    if (slot == module_count) ++module_count;
    printf("[Kernel] Registered module '%s' on port %d\n", name, port);
    return port;
}

int kernel_replace_module(const char* name, const KernelModule* replacement) {
    if (!name || !replacement) return -1;
    for (int i = 0; i < module_count; ++i) {
        RegisteredModule* entry = &registered_modules[i];
        if (!entry->active || strcmp(entry->name, name) != 0) continue;
        if (replacement->priority != entry->module.priority) return -1;

        KernelModule next = *replacement;
        next.self_port = entry->port;
        entry->module = next;
        return 0;
    }
    return -1;
}

int kernel_unregister_module(const char* name) {
    if (!name) return -1;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) {
            if (scheduler_unregister_capability(&kernel_scheduler, name) != 0) return -1;
            if (port_destroy(get_port_manager(), registered_modules[i].port) != 0) return -1;
            registered_modules[i].active = 0;
            printf("[Kernel] Unregistered module '%s'\n", name);
            return 0;
        }
    }
    return -1;
}

static const char* message_type_name(MessageType type) {
    switch (type) {
        case MSG_REQUEST:   return "MSG_REQUEST";
        case MSG_RESPONSE:  return "MSG_RESPONSE";
        case MSG_BROADCAST: return "MSG_BROADCAST";
        case MSG_NOTIFY:    return "MSG_NOTIFY";
        case MSG_ERROR:     return "MSG_ERROR";
        case MSG_TIMER:     return "MSG_TIMER";
        case MSG_SHUTDOWN:  return "MSG_SHUTDOWN";
        case MSG_OBSERVATION: return "MSG_OBSERVATION";
        case MSG_NONE:      return "MSG_NONE";
        default:            return "MSG_UNKNOWN";
    }
}

/* Router consultation on the send path (issue #12,
 * NERVOUS_SYSTEM.md §4.6), installed as the port manager's send
 * hook so every sender — kernel_send and direct port_send alike —
 * passes the same choke point before enqueue. The routing table
 * declares intended connections; a send along an undeclared
 * connection is still delivered but counted, so the table
 * converges to truth (default-deny is not flipped). An explicit
 * blocking deny rule drops the message: counted, logged, never
 * queued, and the send fails. Advisory rules never block
 * (router_lookup reports them allowed). Remote-ingress sends are
 * judged by their authenticated remote source name, not as
 * "system", so a local system deny cannot silently drop
 * authorized remote traffic — and an explicit deny naming the
 * remote source does drop it. */
static int kernel_router_hook(int from_port, int to_port, MessageType type,
                              const char* remote_source) {
    const char* source = remote_source ? remote_source : "system";
    const char* target = "unknown";
    PortManager* pm = get_port_manager();
    if (pm && from_port >= 0 && from_port < MAX_PORTS &&
        pm->ports[from_port].name[0] != '\0') {
        source = pm->ports[from_port].name;
    }
    if (pm && to_port >= 0 && to_port < MAX_PORTS &&
        pm->ports[to_port].name[0] != '\0') {
        target = pm->ports[to_port].name;
    }
    int verdict = router_lookup(router_module_state(), source, target,
                                message_type_name(type));
    if (verdict > 0) {
        stats.router_allowed++;
        return 0;
    }
    if (verdict == 0) {
        stats.router_denied++;
        LOG(LOG_WARN, "router denied send %s -> %s (%s); dropped",
            source, target, message_type_name(type));
        return 1;
    }
    stats.router_undeclared++;
    return 0;
}

int kernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type) {
    return kernel_send_typed(from_port, to_module, data, size, type, 0);
}

int kernel_send_typed(int from_port, const char* to_module, const void* data, size_t size, MessageType type, uintptr_t user_data) {
    int to_port = port_find(get_port_manager(), to_module);
    if (to_port < 0) return -1;
    int result = port_send_typed(get_port_manager(), from_port, to_port, data, size, type, user_data);
    if (result == 0) {
        stats.total_messages++;
        port_notify(get_port_manager(), to_port);
    }
    return result;
}

int kernel_send_remote_typed(const char* remote_source,
                             const char* remote_principal,
                             const char* to_module, const void* data,
                             size_t size, MessageType type,
                             uintptr_t user_data) {
    int to_port;
    int result;
    if (!remote_source || !remote_source[0] ||
        strlen(remote_source) >= 32 ||
        !remote_principal || !remote_principal[0] ||
        strlen(remote_principal) >= 64 ||
        !to_module || !to_module[0] ||
        size > MAX_MESSAGE_SIZE || (size > 0 && !data) ||
        type <= MSG_NONE || type > MSG_OBSERVATION) return -1;
    to_port = port_find(get_port_manager(), to_module);
    if (to_port < 0) return -1;
    result = port_send_remote_typed(get_port_manager(), to_port, data, size,
                                    type, user_data, remote_source,
                                    remote_principal);
    if (result == 0) {
        stats.total_messages++;
        port_notify(get_port_manager(), to_port);
    }
    return result;
}

int kernel_broadcast(int from_port, const void* data, size_t size) {
    int sent = 0;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].port != from_port && registered_modules[i].active) {
            if (port_send(get_port_manager(), from_port, registered_modules[i].port, data, size, MSG_BROADCAST) == 0) {
                sent++;
                port_notify(get_port_manager(), registered_modules[i].port);
            }
        }
    }
    stats.total_messages += sent;
    return sent;
}

int kernel_wake_module(const char* module_name) {
    int port = kernel_get_port(module_name);
    if (port < 0) return -1;
    /* MSG_NONE is a control token: it wakes the mailbox without
     * pretending to be domain data or invoking handle_message. */
    if (port_send(get_port_manager(), -1, port, NULL, 0, MSG_NONE) != 0) return -1;
    stats.total_messages++;
    port_notify(get_port_manager(), port);
    return 0;
}

static double message_urgency(MessageType type) {
    switch (type) {
        case MSG_ERROR:
        case MSG_SHUTDOWN:  return 1.0;
        case MSG_REQUEST:   return 0.85;
        case MSG_TIMER:     return 0.65;
        case MSG_NOTIFY:    return 0.55;
        case MSG_OBSERVATION: return 0.55; /* same as MSG_NOTIFY, its closest analog */
        case MSG_BROADCAST: return 0.40;
        case MSG_NONE:      return 0.30;
        case MSG_RESPONSE:  return 0.25;
        default:            return 0.20;
    }
}

static RegisteredModule* registered_by_name(const char* name) {
    if (!name) return NULL;
    for (int i = 0; i < module_count; ++i)
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0)
            return &registered_modules[i];
    return NULL;
}

static void execute_mailbox_work(RegisteredModule* rm) {
    if (!rm || !rm->active) return;
    int mailbox_woken = 0;
    int activation_accepted = 0;
    int succeeded = 1;
    int64_t started = clock_now_ms();
    while (rm->active && port_available(get_port_manager(), rm->port) > 0) {
        Message msg;
        if (port_receive(get_port_manager(), rm->port, &msg) != 0) continue;
        mailbox_woken = 1;
        if (msg.type == MSG_NONE) {
            activation_accepted = 1;
            continue;
        }

        int result = -1;
        if (rm->module.handle_message) {
            result = rm->module.handle_message(&msg);
        } else {
            fprintf(stderr, "[Kernel] module '%s' has no message handler; message rejected\n",
                    rm->name);
        }

        /* Account for each message independently. A rejected message remains
         * a supervised failure, but does not poison a separate valid
         * activation later in this same mailbox drain. */
        reactor_note_handler_result(rm->name, result);
        if (result == 0) activation_accepted = 1;
        else succeeded = 0;

        /* Supervision may unregister the module while handling a failure. */
        if (!rm->active) break;
    }
    if (mailbox_woken && activation_accepted && rm->active &&
        rm->module.run_autonomous) {
        rm->module.run_autonomous(rm->module.state);
        stats.modules_woken++;
    }
    if (mailbox_woken) {
        double runtime_ms = (double)(clock_now_ms() - started);
        scheduler_report_outcome(&kernel_scheduler, rm->name, succeeded, runtime_ms);
    }
}
int kernel_poll_once(long timeout_ms) {
    stats.total_wakeups++;
    int64_t start_wait = clock_now_ms();

    /* Process causal chains in bounded rounds: a handler may enqueue a
     * response or notification for a module already scanned this round.
     * The next round sees that event without introducing periodic polling. */
    int round = 0;
    for (; round < 64 && !shutdown_requested; ++round) {
        /* Arbitrate queued bus frames into receiver mailboxes
         * before scanning for ready work: a frame published before
         * this poll, or by a handler in an earlier round (typed TX
         * announcements included), is delivered and handled in
         * this same poll. A blocked frame (full receiver mailbox)
         * stays queued; the drain below frees the mailbox and the
         * next round retries. No hook installed (bus not linked)
         * means no bus queue exists to dispatch. */
        if (bus_dispatch_hook) {
            int dispatched = bus_dispatch_hook(KERNEL_BUS_FRAMES_PER_ROUND);
            if (dispatched > 0) stats.bus_frames_dispatched += dispatched;
        }
        int ready_count = 0;
        for (int i = 0; i < module_count; ++i) {
            RegisteredModule* rm = &registered_modules[i];
            if (!rm->active || port_available(get_port_manager(), rm->port) <= 0) continue;
            Message first;
            if (port_peek(get_port_manager(), rm->port, &first) != 0) continue;
            SchedulerWork work = {0};
            work.id = next_work_id++;
            if (work.id == 0) work.id = next_work_id++;
            safe_strcpy(work.capability, rm->name, sizeof(work.capability));
            work.urgency = message_urgency(first.type);
            work.importance = (first.type == MSG_ERROR || first.type == MSG_SHUTDOWN) ? 1.0 : 0.5;
            work.enqueued_ms = (uint64_t)clock_now_ms();
            if (scheduler_submit_work(&kernel_scheduler, &work) == 0) {
                ++ready_count;
            } else {
                LOG(LOG_WARN, "scheduler rejected ready mailbox for '%s'", rm->name);
            }
        }
        if (ready_count == 0) break;

        SchedulerWork selected;
        while (!shutdown_requested &&
               scheduler_next_work(&kernel_scheduler, (uint64_t)clock_now_ms(), &selected) == 1) {
            if (shutdown_requested) break;
            RegisteredModule* rm = registered_by_name(selected.capability);
            if (rm) execute_mailbox_work(rm);
            /* A signal-driven shutdown completes the current mailbox drain,
             * then leaves all other queued work for shutdown cleanup to drop. */
            if (shutdown_requested) break;
        }
        if (shutdown_requested) break;
    }

    if (shutdown_requested || round == 64 || timeout_ms == 0) return 0;
    /* This bounded wait only observes signal-handler shutdown flags; a
     * timeout never schedules application work. */
    long remaining = timeout_ms < 0 ? 250 : timeout_ms;
    if (timeout_ms > 0) {
        int64_t elapsed = clock_now_ms() - start_wait;
        remaining = (elapsed >= timeout_ms) ? 0 : (long)((int64_t)timeout_ms - elapsed);
    }
    stats.idle_cycles++;
    return port_wait(get_port_manager(), -1, NULL, remaining);
}

void kernel_run(void) {
    printf("[Kernel] Event loop started (blocking event wait)\n");
    while (!shutdown_requested) kernel_poll_once(-1);
    printf("[Kernel] Event loop stopped\n");
}

int kernel_get_port(const char* module_name) {
    return port_find(get_port_manager(), module_name);
}

void kernel_set_module_state(const char* name, void* state) {
    if (!name) return;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) {
            registered_modules[i].module.state = state;
            return;
        }
    }
}

int kernel_set_module_handler(const char* name, int (*handler)(const Message* msg)) {
    if (!name || !handler) return -1;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) {
            registered_modules[i].module.handle_message = handler;
            return 0;
        }
    }
    return -1;
}

int kernel_module_count(void) {
    int active_count = 0;
    for (int i = 0; i < module_count; ++i) {
        if (registered_modules[i].active) ++active_count;
    }
    return active_count;
}

const char* kernel_module_name(int index) {
    if (index < 0) return NULL;
    int active_index = 0;
    for (int i = 0; i < module_count; ++i) {
        if (!registered_modules[i].active) continue;
        if (active_index++ == index) return registered_modules[i].name;
    }
    return NULL;
}

const KernelStats* kernel_get_stats(void) {
    stats.uptime_ms = clock_now_ms() - kernel_started_ms;
    return &stats;
}

void kernel_request_shutdown(void) {
    shutdown_requested = 1;
}

int kernel_shutdown_requested(void) {
    return shutdown_requested;
}

void kernel_shutdown(void) {
    kernel_request_shutdown();
    port_notify(get_port_manager(), -1);
}
