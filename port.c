#include "port.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <errno.h>
#endif

#ifndef _WIN32
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    unsigned int pending_signals;
} WaitHandle;
#endif

static PortManager global_port_manager = {0};

PortManager* get_port_manager(void) {
    return &global_port_manager;
}

static void* create_wait_handle(void) {
#ifdef _WIN32
    return CreateEvent(NULL, FALSE, FALSE, NULL);
#else
    WaitHandle* handle = malloc(sizeof(*handle));
    if (!handle) return NULL;
    if (pthread_mutex_init(&handle->mutex, NULL) != 0) {
        free(handle);
        return NULL;
    }
    if (pthread_cond_init(&handle->cond, NULL) != 0) {
        pthread_mutex_destroy(&handle->mutex);
        free(handle);
        return NULL;
    }
    handle->pending_signals = 0;
    return handle;
#endif
}

static void destroy_wait_handle(void* opaque) {
    if (!opaque) return;
#ifdef _WIN32
    CloseHandle((HANDLE)opaque);
#else
    WaitHandle* handle = opaque;
    pthread_cond_destroy(&handle->cond);
    pthread_mutex_destroy(&handle->mutex);
    free(handle);
#endif
}

static void signal_wait_handle(void* opaque) {
    if (!opaque) return;
#ifdef _WIN32
    SetEvent((HANDLE)opaque);
#else
    WaitHandle* handle = opaque;
    pthread_mutex_lock(&handle->mutex);
    if (handle->pending_signals < UINT_MAX) handle->pending_signals = 1;
    pthread_cond_signal(&handle->cond);
    pthread_mutex_unlock(&handle->mutex);
#endif
}

static int wait_on_handle(void* opaque, long timeout_ms) {
    if (!opaque) return -1;
#ifdef _WIN32
    DWORD wait_ms = (timeout_ms < 0) ? INFINITE :
                    (timeout_ms > MAXDWORD - 1 ? MAXDWORD - 1 : (DWORD)timeout_ms);
    DWORD result = WaitForSingleObject((HANDLE)opaque, wait_ms);
    return (result == WAIT_OBJECT_0) ? 0 : -1;
#else
    WaitHandle* handle = opaque;
    int result = 0;
    struct timespec deadline;

    if (timeout_ms >= 0) {
        if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) return -1;
        deadline.tv_sec += timeout_ms / 1000;
        deadline.tv_nsec += (timeout_ms % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }
    }

    pthread_mutex_lock(&handle->mutex);
    while (handle->pending_signals == 0) {
        if (timeout_ms < 0) {
            result = pthread_cond_wait(&handle->cond, &handle->mutex);
        } else {
            result = pthread_cond_timedwait(&handle->cond, &handle->mutex, &deadline);
        }
        if (result == ETIMEDOUT) break;
        if (result != 0) break;
    }

    if (result == 0 && handle->pending_signals > 0) {
        handle->pending_signals--;
    }
    pthread_mutex_unlock(&handle->mutex);
    return result == 0 ? 0 : -1;
#endif
}

void port_manager_init(PortManager* pm) {
    if (!pm) return;
    memset(pm, 0, sizeof(*pm));
    for (int i = 0; i < MAX_PORTS; i++) {
        pm->ports[i].port_id = -1;
        pm->ports[i].wait_handle = create_wait_handle();
    }
    pm->global_wait_handle = create_wait_handle();
}

void port_manager_destroy(PortManager* pm) {
    if (!pm) return;
    for (int i = 0; i < MAX_PORTS; i++) {
        destroy_wait_handle(pm->ports[i].wait_handle);
        pm->ports[i].wait_handle = NULL;
        pm->ports[i].port_id = -1;
    }
    destroy_wait_handle(pm->global_wait_handle);
    pm->global_wait_handle = NULL;
    pm->port_count = 0;
}

int port_create(PortManager* pm, const char* name) {
    if (!pm || !name || name[0] == '\0' || pm->port_count >= MAX_PORTS) return -1;
    if (!pm->global_wait_handle) return -1;
    if (port_find(pm, name) >= 0) return -1;

    Port* p = &pm->ports[pm->port_count];
    if (!p->wait_handle) return -1;
    p->port_id = pm->port_count;
    strncpy(p->name, name, sizeof(p->name) - 1);
    p->name[sizeof(p->name) - 1] = '\0';
    p->queue_head = 0;
    p->queue_tail = 0;
    p->message_count = 0;
    p->has_waiters = 0;

    pm->port_count++;
    return p->port_id;
}

int port_find(PortManager* pm, const char* name) {
    if (!pm || !name) return -1;
    for (int i = 0; i < pm->port_count; i++) {
        if (strcmp(pm->ports[i].name, name) == 0) return pm->ports[i].port_id;
    }
    return -1;
}

int port_send(PortManager* pm, int from_port, int to_port, const void* data, size_t size, MessageType type) {
    if (!pm || to_port < 0 || to_port >= pm->port_count ||
        size > MAX_MESSAGE_SIZE || (size > 0 && !data)) return -1;

    Port* p = &pm->ports[to_port];
    if (p->message_count >= MAX_MESSAGES) return -1;

    Message* m = &p->queue[p->queue_tail];
    if (size > 0) memcpy(m->data, data, size);
    m->size = size;
    m->from_port = from_port;
    m->to_port = to_port;
    m->type = type;
    m->timestamp = (long)time(NULL);
    m->user_data = 0;

    p->queue_tail = (p->queue_tail + 1) % MAX_MESSAGES;
    p->message_count++;
    signal_wait_handle(p->wait_handle);
    signal_wait_handle(pm->global_wait_handle);
    return 0;
}

int port_send_typed(PortManager* pm, int from_port, int to_port, const void* data, size_t size, MessageType type, uintptr_t user_data) {
    if (!pm || to_port < 0 || to_port >= pm->port_count ||
        size > MAX_MESSAGE_SIZE || (size > 0 && !data)) return -1;

    Port* p = &pm->ports[to_port];
    if (p->message_count >= MAX_MESSAGES) return -1;

    Message* m = &p->queue[p->queue_tail];
    if (size > 0) memcpy(m->data, data, size);
    m->size = size;
    m->from_port = from_port;
    m->to_port = to_port;
    m->type = type;
    m->timestamp = (long)time(NULL);
    m->user_data = user_data;

    p->queue_tail = (p->queue_tail + 1) % MAX_MESSAGES;
    p->message_count++;
    signal_wait_handle(p->wait_handle);
    signal_wait_handle(pm->global_wait_handle);
    return 0;
}

int port_broadcast(PortManager* pm, int from_port, const void* data, size_t size, MessageType type) {
    if (!pm) return -1;
    int sent = 0;
    for (int i = 0; i < pm->port_count; i++) {
        if (pm->ports[i].port_id != from_port &&
            port_send(pm, from_port, pm->ports[i].port_id, data, size, type) == 0) {
            sent++;
        }
    }
    return sent;
}

int port_receive(PortManager* pm, int port, Message* msg) {
    if (!pm || port < 0 || port >= pm->port_count || !msg) return -1;
    Port* p = &pm->ports[port];
    if (p->message_count == 0) return -1;

    *msg = p->queue[p->queue_head];
    p->queue_head = (p->queue_head + 1) % MAX_MESSAGES;
    p->message_count--;
    return 0;
}

int port_peek(PortManager* pm, int port, Message* msg) {
    if (!pm || port < 0 || port >= pm->port_count || !msg) return -1;
    Port* p = &pm->ports[port];
    if (p->message_count == 0) return -1;
    *msg = p->queue[p->queue_head];
    return 0;
}

int port_available(PortManager* pm, int port) {
    if (!pm || port < 0 || port >= pm->port_count) return 0;
    return pm->ports[port].message_count;
}

void port_clear(PortManager* pm, int port) {
    if (!pm || port < 0 || port >= pm->port_count) return;
    Port* p = &pm->ports[port];
    p->queue_head = 0;
    p->queue_tail = 0;
    p->message_count = 0;
}

int port_wait(PortManager* pm, int port, Message* msg, long timeout_ms) {
    if (!pm) return -1;

    if (port >= 0 && port < pm->port_count) {
        Port* p = &pm->ports[port];
        if (msg && port_receive(pm, port, msg) == 0) {
            (void)wait_on_handle(p->wait_handle, 0);
            return 0;
        }
        if (wait_on_handle(p->wait_handle, timeout_ms) != 0) return -1;
        return msg ? port_receive(pm, port, msg) : 0;
    }

    return wait_on_handle(pm->global_wait_handle, timeout_ms);
}

void port_notify(PortManager* pm, int port) {
    if (!pm) return;
    if (port >= 0 && port < pm->port_count) {
        signal_wait_handle(pm->ports[port].wait_handle);
    }
    signal_wait_handle(pm->global_wait_handle);
}
