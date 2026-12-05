#include "port.h"
#include "unused.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#endif

static PortManager global_port_manager = {0};

PortManager* get_port_manager(void) {
    return &global_port_manager;
}

static void* create_wait_handle(void) {
#ifdef _WIN32
    return CreateEvent(NULL, FALSE, FALSE, NULL);  // auto-reset event
#else
    // Allocate a struct with mutex + condvar
    struct {
        pthread_mutex_t mutex;
        pthread_cond_t cond;
    }* cv = malloc(sizeof(*cv));
    pthread_mutex_init(&cv->mutex, NULL);
    pthread_cond_init(&cv->cond, NULL);
    return cv;
#endif
}

static UNUSED void destroy_wait_handle(void* handle) {
    if (!handle) return;
#ifdef _WIN32
    CloseHandle((HANDLE)handle);
#else
    struct { pthread_mutex_t mutex; pthread_cond_t cond; }* cv = handle;
    pthread_cond_destroy(&cv->cond);
    pthread_mutex_destroy(&cv->mutex);
    free(cv);
#endif
}

static void signal_wait_handle(void* handle) {
    if (!handle) return;
#ifdef _WIN32
    SetEvent((HANDLE)handle);
#else
    struct { pthread_mutex_t mutex; pthread_cond_t cond; }* cv = handle;
    pthread_mutex_lock(&cv->mutex);
    pthread_cond_signal(&cv->cond);
    pthread_mutex_unlock(&cv->mutex);
#endif
}

static int wait_on_handle(void* handle, long timeout_ms) {
    if (!handle) return -1;
#ifdef _WIN32
    DWORD wait_ms = (timeout_ms < 0) ? INFINITE : (DWORD)timeout_ms;
    DWORD result = WaitForSingleObject((HANDLE)handle, wait_ms);
    return (result == WAIT_OBJECT_0) ? 0 : -1;
#else
    struct { pthread_mutex_t mutex; pthread_cond_t cond; }* cv = handle;
    if (timeout_ms < 0) {
        pthread_mutex_lock(&cv->mutex);
        int result = pthread_cond_wait(&cv->cond, &cv->mutex);
        pthread_mutex_unlock(&cv->mutex);
        return result == 0 ? 0 : -1;
    } else {
        struct timespec ts;
        struct timeval tv;
        gettimeofday(&tv, NULL);
        long long usec = (long long)tv.tv_sec * 1000000LL + (long long)tv.tv_usec + (long long)timeout_ms * 1000LL;
        ts.tv_sec = usec / 1000000LL;
        ts.tv_nsec = (usec % 1000000LL) * 1000LL;
        pthread_mutex_lock(&cv->mutex);
        int result = pthread_cond_timedwait(&cv->cond, &cv->mutex, &ts);
        pthread_mutex_unlock(&cv->mutex);
        return result == 0 ? 0 : -1;
    }
#endif
}

void port_manager_init(PortManager* pm) {
    if (!pm) return;
    memset(pm, 0, sizeof(PortManager));
    for (int i = 0; i < MAX_PORTS; i++) {
        pm->ports[i].port_id = -1;
        pm->ports[i].queue_head = 0;
        pm->ports[i].queue_tail = 0;
        pm->ports[i].message_count = 0;
        pm->ports[i].wait_handle = create_wait_handle();
        pm->ports[i].has_waiters = 0;
    }
    pm->global_wait_handle = create_wait_handle();
}

int port_create(PortManager* pm, const char* name) {
    if (!pm || !name || pm->port_count >= MAX_PORTS) return -1;

    Port* p = &pm->ports[pm->port_count];
    p->port_id = pm->port_count;
    strncpy(p->name, name, 31);
    p->name[31] = '\0';
    p->queue_head = 0;
    p->queue_tail = 0;
    p->message_count = 0;
    p->wait_handle = create_wait_handle();
    p->has_waiters = 0;

    pm->port_count++;
    return p->port_id;
}

int port_find(PortManager* pm, const char* name) {
    if (!pm || !name) return -1;
    for (int i = 0; i < pm->port_count; i++) {
        if (strcmp(pm->ports[i].name, name) == 0) {
            return pm->ports[i].port_id;
        }
    }
    return -1;
}

int port_send(PortManager* pm, int from_port, int to_port, const void* data, size_t size, MessageType type) {
    if (!pm || to_port < 0 || to_port >= pm->port_count || size > MAX_MESSAGE_SIZE) return -1;

    Port* p = &pm->ports[to_port];
    if (p->message_count >= MAX_MESSAGES) return -1;

    Message* m = &p->queue[p->queue_tail];
    if (data && size > 0) {
        memcpy(m->data, data, size);
    }
    m->size = size;
    m->from_port = from_port;
    m->to_port = to_port;
    m->type = type;
    m->timestamp = time(NULL);
    m->user_data = 0;

    p->queue_tail = (p->queue_tail + 1) % MAX_MESSAGES;
    p->message_count++;

    // Signal any waiters on this port
    if (p->has_waiters) {
        signal_wait_handle(p->wait_handle);
        p->has_waiters = 0;
    }
    // Signal global waiters
    signal_wait_handle(pm->global_wait_handle);

    return 0;
}

int port_send_typed(PortManager* pm, int from_port, int to_port, const void* data, size_t size, MessageType type, uintptr_t user_data) {
    if (!pm || to_port < 0 || to_port >= pm->port_count || size > MAX_MESSAGE_SIZE) return -1;

    Port* p = &pm->ports[to_port];
    if (p->message_count >= MAX_MESSAGES) return -1;

    Message* m = &p->queue[p->queue_tail];
    if (data && size > 0) {
        memcpy(m->data, data, size);
    }
    m->size = size;
    m->from_port = from_port;
    m->to_port = to_port;
    m->type = type;
    m->timestamp = time(NULL);
    m->user_data = user_data;

    p->queue_tail = (p->queue_tail + 1) % MAX_MESSAGES;
    p->message_count++;

    if (p->has_waiters) {
        signal_wait_handle(p->wait_handle);
        p->has_waiters = 0;
    }
    signal_wait_handle(pm->global_wait_handle);

    return 0;
}

int port_broadcast(PortManager* pm, int from_port, const void* data, size_t size, MessageType type) {
    int sent = 0;
    for (int i = 0; i < pm->port_count; i++) {
        if (pm->ports[i].port_id != from_port) {
            if (port_send(pm, from_port, pm->ports[i].port_id, data, size, type) == 0) {
                sent++;
            }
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

// Event-driven waiting
int port_wait(PortManager* pm, int port, Message* msg, long timeout_ms) {
    if (!pm) return -1;
    
    if (port >= 0 && port < pm->port_count) {
        Port* p = &pm->ports[port];
        if (p->message_count > 0) {
            return port_receive(pm, port, msg);
        }
        p->has_waiters = 1;
        return wait_on_handle(p->wait_handle, timeout_ms);
    }
    
    // Wait on global handle (any port)
    return wait_on_handle(pm->global_wait_handle, timeout_ms);
}

void port_notify(PortManager* pm, int port) {
    if (!pm) return;
    if (port >= 0 && port < pm->port_count) {
        signal_wait_handle(pm->ports[port].wait_handle);
    }
    signal_wait_handle(pm->global_wait_handle);
}