/*
 * port.c — the in-process port fabric: message transport.
 *
 * PortManager owns bounded per-port queues; port_create/send/peek
 * move Message envelopes between module ports. This is the only
 * shipping transport (in-process queues). See docs/PROTOCOLS.md
 * for what flows today.
 */

#include "port.h"
#include "clock.h"
#include "checked_alloc.h"

#include <string.h>
#include <time.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <errno.h>
#endif

typedef struct {
#ifdef _WIN32
    CRITICAL_SECTION mutex;
    CONDITION_VARIABLE cond;
#else
    pthread_mutex_t mutex;
    pthread_cond_t cond;
#endif
    unsigned int pending_signals;
} WaitHandle;

static PortManager global_port_manager = {0};

PortManager* get_port_manager(void) {
    return &global_port_manager;
}


static WaitHandle* wait_handle_create(void) {
    WaitHandle* handle = (WaitHandle*)xcalloc(1, sizeof(*handle));
    if (!handle) return NULL;
#ifdef _WIN32
    InitializeCriticalSection(&handle->mutex);
    InitializeConditionVariable(&handle->cond);
#else
    if (pthread_mutex_init(&handle->mutex, NULL) != 0) {
        free(handle);
        return NULL;
    }
    if (pthread_cond_init(&handle->cond, NULL) != 0) {
        pthread_mutex_destroy(&handle->mutex);
        free(handle);
        return NULL;
    }
#endif
    return handle;
}

static void wait_handle_destroy(void* opaque) {
    WaitHandle* handle = (WaitHandle*)opaque;
    if (!handle) return;
#ifdef _WIN32
    DeleteCriticalSection(&handle->mutex);
#else
    pthread_cond_destroy(&handle->cond);
    pthread_mutex_destroy(&handle->mutex);
#endif
    free(handle);
}

static void wait_handle_lock(WaitHandle* handle) {
#ifdef _WIN32
    EnterCriticalSection(&handle->mutex);
#else
    pthread_mutex_lock(&handle->mutex);
#endif
}

static void wait_handle_unlock(WaitHandle* handle) {
#ifdef _WIN32
    LeaveCriticalSection(&handle->mutex);
#else
    pthread_mutex_unlock(&handle->mutex);
#endif
}

/* The caller holds handle->mutex. A condition wait releases it atomically. */
static int wait_handle_wait_locked(WaitHandle* handle, long timeout_ms,
                                   const struct timespec* deadline) {
    int result = 0;
#ifdef _WIN32
    (void)deadline;
    DWORD wait_ms = timeout_ms < 0 ? INFINITE :
                    (timeout_ms > MAXDWORD - 1 ? MAXDWORD - 1 : (DWORD)timeout_ms);
    while (handle->pending_signals == 0) {
        if (!SleepConditionVariableCS(&handle->cond, &handle->mutex, wait_ms)) {
            DWORD error = GetLastError();
            if (error == ERROR_TIMEOUT) return -1;
            return -1;
        }
    }
#else
    while (handle->pending_signals == 0) {
        result = timeout_ms < 0
            ? pthread_cond_wait(&handle->cond, &handle->mutex)
            : pthread_cond_timedwait(&handle->cond, &handle->mutex, deadline);
        if (result == ETIMEDOUT || result != 0) return -1;
    }
#endif
    if (handle->pending_signals > 0) handle->pending_signals = 0;
    return result == 0 ? 0 : -1;
}


/* Wait once; the caller rechecks its own predicate while holding the mutex. */
static int wait_condition_locked(WaitHandle* handle, long timeout_ms,
                                 const struct timespec* deadline) {
#ifdef _WIN32
    (void)deadline;
    DWORD wait_ms = timeout_ms < 0 ? INFINITE :
                    (timeout_ms > MAXDWORD - 1 ? MAXDWORD - 1 : (DWORD)timeout_ms);
    return SleepConditionVariableCS(&handle->cond, &handle->mutex, wait_ms) ? 0 : -1;
#else
    int result = timeout_ms < 0
        ? pthread_cond_wait(&handle->cond, &handle->mutex)
        : pthread_cond_timedwait(&handle->cond, &handle->mutex, deadline);
    return result == 0 ? 0 : -1;
#endif
}

static int wait_handle_wait(void* opaque, long timeout_ms) {
    WaitHandle* handle = (WaitHandle*)opaque;
    if (!handle) return -1;

    struct timespec deadline = {0, 0};
#ifndef _WIN32
    if (timeout_ms >= 0) {
        if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) return -1;
        deadline.tv_sec += timeout_ms / 1000;
        deadline.tv_nsec += (timeout_ms % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }
    }
#endif

    wait_handle_lock(handle);
    int result = wait_handle_wait_locked(handle, timeout_ms, &deadline);
    wait_handle_unlock(handle);
    return result;
}

static void wait_handle_signal(void* opaque) {
    WaitHandle* handle = (WaitHandle*)opaque;
    if (!handle) return;
    wait_handle_lock(handle);
    handle->pending_signals = 1;
#ifdef _WIN32
    WakeConditionVariable(&handle->cond);
#else
    pthread_cond_broadcast(&handle->cond);
#endif
    wait_handle_unlock(handle);
}

static int valid_port_locked(const PortManager* pm, int port) {
    return port >= 0 && port < pm->port_count &&
           pm->ports[port].port_id == port;
}

static int port_find_unlocked(PortManager* pm, const char* name) {
    for (int i = 0; i < pm->port_count; ++i) {
        if (pm->ports[i].port_id >= 0 && strcmp(pm->ports[i].name, name) == 0) return pm->ports[i].port_id;
    }
    return -1;
}

static int port_receive_locked(Port* port, Message* msg) {
    if (port->message_count == 0) return -1;
    *msg = port->queue[port->queue_head];
    port->queue_head = (port->queue_head + 1) % MAX_MESSAGES;
    port->message_count--;
    if (port->message_count == 0) {
        WaitHandle* handle = (WaitHandle*)port->wait_handle;
        handle->pending_signals = 0;
    }
    return 0;
}

void port_manager_init(PortManager* pm) {
    if (!pm) return;
    memset(pm, 0, sizeof(*pm));
    pm->manager_lock_handle = wait_handle_create();
    pm->global_wait_handle = wait_handle_create();
    for (int i = 0; i < MAX_PORTS; ++i) {
        pm->ports[i].port_id = -1;
        pm->ports[i].wait_handle = wait_handle_create();
        if (!pm->ports[i].wait_handle) break;
    }
}

void port_manager_destroy(PortManager* pm) {
    if (!pm) return;
    for (int i = 0; i < MAX_PORTS; ++i) {
        wait_handle_destroy(pm->ports[i].wait_handle);
        pm->ports[i].wait_handle = NULL;
        pm->ports[i].port_id = -1;
    }
    wait_handle_destroy(pm->global_wait_handle);
    wait_handle_destroy(pm->manager_lock_handle);
    pm->global_wait_handle = NULL;
    pm->manager_lock_handle = NULL;
    pm->port_count = 0;
}

int port_create(PortManager* pm, const char* name) {
    if (!pm || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(pm->ports[0].name) ||
        !pm->manager_lock_handle || !pm->global_wait_handle) return -1;

    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (port_find_unlocked(pm, name) >= 0) {
        wait_handle_unlock(manager_lock);
        return -1;
    }

    int slot = -1;
    for (int i = 0; i < pm->port_count; ++i) {
        if (pm->ports[i].port_id < 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (pm->port_count >= MAX_PORTS) {
            wait_handle_unlock(manager_lock);
            return -1;
        }
        slot = pm->port_count++;
    }

    Port* port = &pm->ports[slot];
    if (!port->wait_handle) {
        if (slot == pm->port_count - 1) --pm->port_count;
        wait_handle_unlock(manager_lock);
        return -1;
    }

    WaitHandle* port_lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(port_lock);
    port->port_id = slot;
    strncpy(port->name, name, sizeof(port->name) - 1);
    port->name[sizeof(port->name) - 1] = '\0';
    port->queue_head = 0;
    port->queue_tail = 0;
    port->message_count = 0;
    port->has_waiters = 0;
    port_lock->pending_signals = 0;
    wait_handle_unlock(port_lock);

    wait_handle_unlock(manager_lock);
    return slot;
}

int port_destroy(PortManager* pm, int port_id) {
    if (!pm || !pm->manager_lock_handle) return -1;
    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, port_id)) {
        wait_handle_unlock(manager_lock);
        return -1;
    }

    Port* port = &pm->ports[port_id];
    WaitHandle* port_lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(port_lock);
    port->port_id = -1;
    port->name[0] = '\0';
    port->queue_head = 0;
    port->queue_tail = 0;
    port->message_count = 0;
    port_lock->pending_signals = 1;
#ifdef _WIN32
    WakeAllConditionVariable(&port_lock->cond);
#else
    pthread_cond_broadcast(&port_lock->cond);
#endif
    wait_handle_unlock(port_lock);
    wait_handle_unlock(manager_lock);

    wait_handle_signal(pm->global_wait_handle);
    return 0;
}

void port_set_send_hook(PortManager* pm, PortSendHook hook) {
    if (!pm) return;
    pm->send_hook = hook;
}

int port_find(PortManager* pm, const char* name) {
    if (!pm || !name || !pm->manager_lock_handle) return -1;
    WaitHandle* lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(lock);
    int result = port_find_unlocked(pm, name);
    wait_handle_unlock(lock);
    return result;
}

static int port_send_internal(PortManager* pm, int from_port, int to_port,
                              const void* data, size_t size, MessageType type,
                              uintptr_t user_data, const char* remote_source,
                              const char* remote_principal) {
    if (!pm || size > MAX_MESSAGE_SIZE || (size > 0 && !data) ||
        !pm->manager_lock_handle) return -1;

    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, to_port)) {
        wait_handle_unlock(manager_lock);
        return -1;
    }
    Port* port = &pm->ports[to_port];
    wait_handle_unlock(manager_lock);

    /* Policy gate (deny-drop flip): consulted before enqueue,
     * outside all locks, so an explicit deny drops the message
     * instead of merely counting it after delivery. */
    if (pm->send_hook &&
        pm->send_hook(from_port, to_port, type, remote_source) != 0) {
        return -1;
    }

    WaitHandle* port_lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(port_lock);
    if (port->port_id != to_port || port->message_count >= MAX_MESSAGES) {
        if (port->port_id == to_port) port->dropped++;   /* full queue: counted, not silent */
        wait_handle_unlock(port_lock);
        return -1;
    }

    Message* message = &port->queue[port->queue_tail];
    if (size > 0) memcpy(message->data, data, size);
    message->size = size;
    message->from_port = from_port;
    message->to_port = to_port;
    message->type = type;
    message->timestamp = time(NULL);
    message->user_data = user_data;
    message->is_remote = remote_source != NULL && remote_principal != NULL;
    message->remote_source[0] = '\0';
    message->remote_principal[0] = '\0';
    if (message->is_remote) {
        strncpy(message->remote_source, remote_source, sizeof(message->remote_source) - 1);
        strncpy(message->remote_principal, remote_principal, sizeof(message->remote_principal) - 1);
    }
    message->ts_ns = clock_now_ns();
    port->queue_tail = (port->queue_tail + 1) % MAX_MESSAGES;
    ++port->message_count;

    port_lock->pending_signals = 1;
#ifdef _WIN32
    WakeConditionVariable(&port_lock->cond);
#else
    pthread_cond_broadcast(&port_lock->cond);
#endif
    wait_handle_unlock(port_lock);

    wait_handle_signal(pm->global_wait_handle);
    return 0;
}

int port_send(PortManager* pm, int from_port, int to_port, const void* data,
              size_t size, MessageType type) {
    return port_send_internal(pm, from_port, to_port, data, size, type, 0, NULL, NULL);
}

int port_send_typed(PortManager* pm, int from_port, int to_port, const void* data,
                    size_t size, MessageType type, uintptr_t user_data) {
    return port_send_internal(pm, from_port, to_port, data, size, type, user_data, NULL, NULL);
}

int port_broadcast(PortManager* pm, int from_port, const void* data, size_t size,
                   MessageType type) {
    if (!pm || !pm->manager_lock_handle) return -1;
    WaitHandle* lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(lock);
    int count = pm->port_count;
    wait_handle_unlock(lock);

    int sent = 0;
    for (int i = 0; i < count; ++i) {
        if (i != from_port &&
            port_send(pm, from_port, i, data, size, type) == 0) ++sent;
    }
    return sent;
}

int port_receive(PortManager* pm, int port_id, Message* message) {
    if (!pm || !message || !pm->manager_lock_handle) return -1;
    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, port_id)) {
        wait_handle_unlock(manager_lock);
        return -1;
    }
    Port* port = &pm->ports[port_id];
    wait_handle_unlock(manager_lock);

    WaitHandle* lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(lock);
    int result = port->port_id == port_id ? port_receive_locked(port, message) : -1;
    wait_handle_unlock(lock);
    return result;
}

int port_peek(PortManager* pm, int port_id, Message* message) {
    if (!pm || !message || !pm->manager_lock_handle) return -1;
    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, port_id)) {
        wait_handle_unlock(manager_lock);
        return -1;
    }
    Port* port = &pm->ports[port_id];
    wait_handle_unlock(manager_lock);

    WaitHandle* lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(lock);
    int result = -1;
    if (port->port_id == port_id && port->message_count > 0) {
        *message = port->queue[port->queue_head];
        result = 0;
    }
    wait_handle_unlock(lock);
    return result;
}

int port_available(PortManager* pm, int port_id) {
    if (!pm || !pm->manager_lock_handle) return 0;
    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, port_id)) {
        wait_handle_unlock(manager_lock);
        return 0;
    }
    Port* port = &pm->ports[port_id];
    wait_handle_unlock(manager_lock);

    WaitHandle* lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(lock);
    int count = port->port_id == port_id ? port->message_count : 0;
    wait_handle_unlock(lock);
    return count;
}

long port_dropped(PortManager* pm, int port_id) {
    if (!pm || !pm->manager_lock_handle) return -1;
    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, port_id)) {
        wait_handle_unlock(manager_lock);
        return -1;
    }
    Port* port = &pm->ports[port_id];
    wait_handle_unlock(manager_lock);

    WaitHandle* lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(lock);
    long dropped = port->port_id == port_id ? port->dropped : -1;
    wait_handle_unlock(lock);
    return dropped;
}

void port_clear(PortManager* pm, int port_id) {
    if (!pm || !pm->manager_lock_handle) return;
    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, port_id)) {
        wait_handle_unlock(manager_lock);
        return;
    }
    Port* port = &pm->ports[port_id];
    wait_handle_unlock(manager_lock);

    WaitHandle* lock = (WaitHandle*)port->wait_handle;
    wait_handle_lock(lock);
    if (port->port_id == port_id) {
        port->queue_head = 0;
        port->queue_tail = 0;
        port->message_count = 0;
        lock->pending_signals = 0;
    }
    wait_handle_unlock(lock);
}

int port_wait(PortManager* pm, int port_id, Message* message, long timeout_ms) {
    if (!pm) return -1;
    if (port_id < 0) return wait_handle_wait(pm->global_wait_handle, timeout_ms);
    if (!pm->manager_lock_handle) return -1;

    WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
    wait_handle_lock(manager_lock);
    if (!valid_port_locked(pm, port_id)) {
        wait_handle_unlock(manager_lock);
        return -1;
    }
    Port* port = &pm->ports[port_id];
    wait_handle_unlock(manager_lock);

    WaitHandle* lock = (WaitHandle*)port->wait_handle;
    if (!message) {
        int wait_result = wait_handle_wait(lock, timeout_ms);
        wait_handle_lock(lock);
        int still_active = port->port_id == port_id;
        wait_handle_unlock(lock);
        return still_active ? wait_result : -1;
    }
    struct timespec deadline = {0, 0};
#ifndef _WIN32
    if (timeout_ms >= 0) {
        if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) return -1;
        deadline.tv_sec += timeout_ms / 1000;
        deadline.tv_nsec += (timeout_ms % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }
    }
#endif

    wait_handle_lock(lock);
    while (port->port_id == port_id && port->message_count == 0) {
        if (wait_condition_locked(lock, timeout_ms, &deadline) != 0) {
            wait_handle_unlock(lock);
            return -1;
        }
    }
    int result = port->port_id == port_id ? port_receive_locked(port, message) : -1;
    wait_handle_unlock(lock);
    return result;
}

void port_notify(PortManager* pm, int port_id) {
    if (!pm) return;
    void* port_handle = NULL;
    if (pm->manager_lock_handle) {
        WaitHandle* manager_lock = (WaitHandle*)pm->manager_lock_handle;
        wait_handle_lock(manager_lock);
        if (valid_port_locked(pm, port_id)) port_handle = pm->ports[port_id].wait_handle;
        wait_handle_unlock(manager_lock);
    }
    if (port_handle) wait_handle_signal(port_handle);
    wait_handle_signal(pm->global_wait_handle);
}

int port_send_remote_typed(PortManager* pm, int to_port, const void* data,
                           size_t size, MessageType type, uintptr_t user_data,
                           const char* remote_source,
                           const char* remote_principal) {
    if (!remote_source || !remote_source[0] ||
        strlen(remote_source) >= sizeof(((Message*)0)->remote_source) ||
        !remote_principal || !remote_principal[0] ||
        strlen(remote_principal) >= sizeof(((Message*)0)->remote_principal)) return -1;
    return port_send_internal(pm, -2, to_port, data, size, type, user_data,
                              remote_source, remote_principal);
}
