/*
 * parallel.c -- bounded work queue + worker pool. See parallel.h.
 * POSIX pthreads and Win32 threads behind a small internal shim,
 * following the port.c precedent.
 */
#include "parallel.h"

#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef CRITICAL_SECTION ParMutex;
typedef CONDITION_VARIABLE ParCond;
typedef HANDLE ParThread;
static int par_mutex_init(ParMutex *m) { InitializeCriticalSection(m); return 0; }
static void par_mutex_destroy(ParMutex *m) { DeleteCriticalSection(m); }
static void par_lock(ParMutex *m) { EnterCriticalSection(m); }
static void par_unlock(ParMutex *m) { LeaveCriticalSection(m); }
static int par_cond_init(ParCond *c) { InitializeConditionVariable(c); return 0; }
static void par_cond_destroy(ParCond *c) { (void)c; }
static void par_wait(ParCond *c, ParMutex *m) { SleepConditionVariableCS(c, m, INFINITE); }
static void par_signal(ParCond *c) { WakeConditionVariable(c); }
static void par_broadcast(ParCond *c) { WakeAllConditionVariable(c); }
#else
#include <pthread.h>
typedef pthread_mutex_t ParMutex;
typedef pthread_cond_t ParCond;
typedef pthread_t ParThread;
static int par_mutex_init(ParMutex *m) { return pthread_mutex_init(m, NULL); }
static void par_mutex_destroy(ParMutex *m) { pthread_mutex_destroy(m); }
static void par_lock(ParMutex *m) { pthread_mutex_lock(m); }
static void par_unlock(ParMutex *m) { pthread_mutex_unlock(m); }
static int par_cond_init(ParCond *c) { return pthread_cond_init(c, NULL); }
static void par_cond_destroy(ParCond *c) { pthread_cond_destroy(c); }
static void par_wait(ParCond *c, ParMutex *m) { pthread_cond_wait(c, m); }
static void par_signal(ParCond *c) { pthread_cond_signal(c); }
static void par_broadcast(ParCond *c) { pthread_cond_broadcast(c); }
#endif

typedef struct {
    ParallelFn fn;
    void *arg;
    uint64_t id;
} ParItem;

struct ParallelPool {
    ParMutex mutex;
    ParCond has_work;
    ParCond idle;
    ParItem *queue;      /* ring buffer, capacity entries */
    size_t capacity;
    size_t head;         /* next to run */
    size_t count;        /* queued */
    size_t running;
    size_t workers;
    ParThread *threads;
    bool closed;
    bool cancel_queued;
    uint64_t next_id;
    uint64_t submitted, completed, failed, cancelled, rejected;
};

static void *worker_main(void *opaque) {
    ParallelPool *pool = (ParallelPool *)opaque;
    for (;;) {
        ParItem item;
        par_lock(&pool->mutex);
        while (pool->count == 0 && !pool->closed)
            par_wait(&pool->has_work, &pool->mutex);
        if (pool->count == 0) { /* closed and drained/cancelled */
            par_unlock(&pool->mutex);
            return NULL;
        }
        item = pool->queue[pool->head];
        pool->head = (pool->head + 1) % pool->capacity;
        pool->count--;
        pool->running++;
        par_unlock(&pool->mutex);

        int rc = item.fn(item.arg);

        par_lock(&pool->mutex);
        pool->running--;
        if (rc == 0) pool->completed++; else pool->failed++;
        if (pool->count == 0 && pool->running == 0)
            par_broadcast(&pool->idle);
        par_unlock(&pool->mutex);
    }
}

#ifdef _WIN32
static DWORD WINAPI worker_entry(LPVOID p) { worker_main(p); return 0; }
#endif

ParallelStatus parallel_pool_create(size_t workers, size_t capacity,
                                    ParallelPool **out) {
    if (!out) return PARALLEL_ERR_INVALID;
    *out = NULL;
    if (workers == 0 || workers > PARALLEL_MAX_WORKERS ||
        capacity == 0 || capacity > PARALLEL_MAX_CAPACITY)
        return PARALLEL_ERR_INVALID;
    ParallelPool *pool = (ParallelPool *)calloc(1, sizeof(*pool));
    if (!pool) return PARALLEL_ERR_SYSTEM;
    pool->queue = (ParItem *)calloc(capacity, sizeof(ParItem));
    pool->threads = (ParThread *)calloc(workers, sizeof(ParThread));
    if (!pool->queue || !pool->threads ||
        par_mutex_init(&pool->mutex) != 0 ||
        par_cond_init(&pool->has_work) != 0 ||
        par_cond_init(&pool->idle) != 0) {
        free(pool->queue); free(pool->threads); free(pool);
        return PARALLEL_ERR_SYSTEM;
    }
    pool->capacity = capacity;
    pool->workers = workers;
    pool->next_id = 1;
    size_t started = 0;
    for (; started < workers; started++) {
#ifdef _WIN32
        pool->threads[started] = CreateThread(NULL, 0, worker_entry, pool, 0, NULL);
        if (!pool->threads[started]) break;
#else
        if (pthread_create(&pool->threads[started], NULL, worker_main, pool) != 0)
            break;
#endif
    }
    if (started != workers) {
        /* Fail closed: stop the workers that did start, join, free. */
        par_lock(&pool->mutex);
        pool->closed = true;
        par_broadcast(&pool->has_work);
        par_unlock(&pool->mutex);
        for (size_t i = 0; i < started; i++) {
#ifdef _WIN32
            WaitForSingleObject(pool->threads[i], INFINITE);
            CloseHandle(pool->threads[i]);
#else
            pthread_join(pool->threads[i], NULL);
#endif
        }
        par_cond_destroy(&pool->idle);
        par_cond_destroy(&pool->has_work);
        par_mutex_destroy(&pool->mutex);
        free(pool->queue); free(pool->threads); free(pool);
        return PARALLEL_ERR_SYSTEM;
    }
    *out = pool;
    return PARALLEL_OK;
}

ParallelStatus parallel_submit(ParallelPool *pool, ParallelFn fn,
                               void *arg, uint64_t *id_out) {
    if (!pool || !fn) return PARALLEL_ERR_INVALID;
    par_lock(&pool->mutex);
    if (pool->closed) {
        pool->rejected++;
        par_unlock(&pool->mutex);
        return PARALLEL_ERR_CLOSED;
    }
    if (pool->count == pool->capacity) {
        pool->rejected++;
        par_unlock(&pool->mutex);
        return PARALLEL_ERR_FULL;
    }
    size_t tail = (pool->head + pool->count) % pool->capacity;
    pool->queue[tail].fn = fn;
    pool->queue[tail].arg = arg;
    pool->queue[tail].id = pool->next_id;
    if (id_out) *id_out = pool->next_id;
    pool->next_id++;
    pool->count++;
    pool->submitted++;
    par_signal(&pool->has_work);
    par_unlock(&pool->mutex);
    return PARALLEL_OK;
}

ParallelStatus parallel_wait_idle(ParallelPool *pool) {
    if (!pool) return PARALLEL_ERR_INVALID;
    par_lock(&pool->mutex);
    while (pool->count != 0 || pool->running != 0)
        par_wait(&pool->idle, &pool->mutex);
    par_unlock(&pool->mutex);
    return PARALLEL_OK;
}

void parallel_stats(const ParallelPool *pool, ParallelStats *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!pool) return;
    /* Stats are read under the lock; the cast is internal only. */
    ParallelPool *p = (ParallelPool *)pool;
    par_lock(&p->mutex);
    out->submitted = p->submitted;
    out->completed = p->completed;
    out->failed = p->failed;
    out->cancelled = p->cancelled;
    out->rejected = p->rejected;
    out->queued = p->count;
    out->running = p->running;
    out->workers = p->workers;
    out->capacity = p->capacity;
    par_unlock(&p->mutex);
}

void parallel_pool_shutdown(ParallelPool *pool, bool cancel_queued) {
    if (!pool) return;
    par_lock(&pool->mutex);
    pool->closed = true;
    if (cancel_queued && pool->count != 0) {
        pool->cancelled += pool->count;
        pool->count = 0;
        pool->head = 0;
    }
    par_broadcast(&pool->has_work);
    par_unlock(&pool->mutex);
    for (size_t i = 0; i < pool->workers; i++) {
#ifdef _WIN32
        WaitForSingleObject(pool->threads[i], INFINITE);
        CloseHandle(pool->threads[i]);
#else
        pthread_join(pool->threads[i], NULL);
#endif
    }
    par_cond_destroy(&pool->idle);
    par_cond_destroy(&pool->has_work);
    par_mutex_destroy(&pool->mutex);
    free(pool->queue);
    free(pool->threads);
    free(pool);
}

/* parallel_for ---------------------------------------------------- */

typedef struct {
    ParallelRangeFn fn;
    void *arg;
    size_t begin, end;
    int rc;
} RangeTask;

static int range_run(void *opaque) {
    RangeTask *t = (RangeTask *)opaque;
    t->rc = t->fn(t->arg, t->begin, t->end);
    return t->rc;
}

ParallelStatus parallel_for(ParallelPool *pool, size_t n, size_t chunks,
                            ParallelRangeFn fn, void *arg,
                            size_t *failed_ranges_out) {
    if (failed_ranges_out) *failed_ranges_out = 0;
    if (!pool || !fn) return PARALLEL_ERR_INVALID;
    if (n == 0) return PARALLEL_OK;
    if (chunks == 0) {
        ParallelStats st;
        parallel_stats(pool, &st);
        chunks = st.workers;
    }
    if (chunks > n) chunks = n;
    RangeTask *tasks = (RangeTask *)calloc(chunks, sizeof(RangeTask));
    if (!tasks) return PARALLEL_ERR_SYSTEM;
    size_t base = n / chunks, rem = n % chunks, pos = 0;
    for (size_t i = 0; i < chunks; i++) {
        size_t len = base + (i < rem ? 1 : 0);
        tasks[i].fn = fn;
        tasks[i].arg = arg;
        tasks[i].begin = pos;
        tasks[i].end = pos + len;
        pos += len;
    }
    ParallelStatus status = PARALLEL_OK;
    size_t submitted = 0;
    for (size_t i = 0; i < chunks; i++) {
        status = parallel_submit(pool, range_run, &tasks[i], NULL);
        if (status != PARALLEL_OK) break;
        submitted++;
    }
    /* Submitted ranges always run to completion before we return,
     * so task storage stays valid. */
    if (submitted != 0) parallel_wait_idle(pool);
    size_t failed = 0;
    for (size_t i = 0; i < submitted; i++)
        if (tasks[i].rc != 0) failed++;
    if (failed_ranges_out) *failed_ranges_out = failed;
    free(tasks);
    return status;
}
