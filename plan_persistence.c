#include "plan_persistence.h"
#include "secure_io.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

/* Payload layout (all integers little-endian, fixed width):
 *   u32 plan_count, u32 plans_completed, u64 next_offer_token
 *   MAX_PLANS plan slots:
 *     target_word[48], steps[MAX_PLAN_STEPS][128] (NUL-padded),
 *     i32 step_count, i32 current_step, i32 step_offered,
 *     u64 offer_token, i32 active, f32 priority bits, i32 status
 *   i32 executor plan_index, u32 task_id, u64 offer_token,
 *   u32 outstanding, u32 task count, u32 next_id, u64 rejected
 *   TASK_EXECUTOR_CAPACITY tasks:
 *     u32 id, payload[96], u64 deadline_ms, u32 attempts,
 *     u32 max_attempts, i32 status, i32 last_result
 */
#define PLAN_SLOT_BYTES (48 + MAX_PLAN_STEPS * 128 + 4 * 5 + 8 + 4)
#define TASK_SLOT_BYTES (4 + TASK_EXECUTOR_TEXT + 8 + 4 + 4 + 4 + 4)
#define PAYLOAD_BYTES (4 + 4 + 8 + MAX_PLANS * PLAN_SLOT_BYTES + \
                       4 + 4 + 8 + 4 + 4 + 4 + 8 + \
                       TASK_EXECUTOR_CAPACITY * TASK_SLOT_BYTES)
#define HEADER_BYTES 19 /* magic 7 + version u32 + length u32 + fnv u32 */

typedef struct {
    unsigned char *buf;
    size_t pos;
    size_t cap;
    int ok;
} Cursor;

static void put_bytes(Cursor *c, const void *src, size_t n) {
    if (!c->ok || c->pos + n > c->cap) { c->ok = 0; return; }
    memcpy(c->buf + c->pos, src, n);
    c->pos += n;
}
static void put_u32(Cursor *c, uint32_t v) {
    unsigned char b[4] = {(unsigned char)v, (unsigned char)(v >> 8),
                          (unsigned char)(v >> 16), (unsigned char)(v >> 24)};
    put_bytes(c, b, sizeof(b));
}
static void put_u64(Cursor *c, uint64_t v) {
    put_u32(c, (uint32_t)v);
    put_u32(c, (uint32_t)(v >> 32));
}
static void put_i32(Cursor *c, int32_t v) { put_u32(c, (uint32_t)v); }
static void put_fixed(Cursor *c, const char *s, size_t n) {
    /* Caller validated NUL termination within n. */
    put_bytes(c, s, n);
}

static void get_bytes(Cursor *c, void *dst, size_t n) {
    if (!c->ok || c->pos + n > c->cap) { c->ok = 0; memset(dst, 0, n); return; }
    memcpy(dst, c->buf + c->pos, n);
    c->pos += n;
}
static uint32_t get_u32(Cursor *c) {
    unsigned char b[4];
    get_bytes(c, b, sizeof(b));
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) |
           ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}
static uint64_t get_u64(Cursor *c) {
    uint64_t lo = get_u32(c);
    return lo | ((uint64_t)get_u32(c) << 32);
}
static int32_t get_i32(Cursor *c) { return (int32_t)get_u32(c); }

static uint32_t fnv1a(const unsigned char *data, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) { h ^= data[i]; h *= 16777619u; }
    return h;
}

static int fixed_string_ok(const char *s, size_t n, int allow_empty) {
    const char *nul = memchr(s, '\0', n);
    if (!nul) return 0;
    if (!allow_empty && nul == s) return 0;
    /* Padding after the terminator must be zero: exact restore. */
    for (const char *p = nul + 1; p < s + n; p++)
        if (*p != '\0') return 0;
    return 1;
}

/* Cross-field consistency shared by save (never write nonsense) and
 * load (never accept it). */
static int state_consistent(const planning_state *ps,
                            unsigned long long next_token,
                            const PlanningExecutor *ex) {
    if (!ps || !ex || next_token == 0) return 0;
    if (ps->plan_count < 0 || ps->plan_count > MAX_PLANS) return 0;
    if (ps->plans_completed < 0 || ps->plans_completed > ps->plan_count)
        return 0;
    int completed = 0;
    for (int i = 0; i < MAX_PLANS; i++) {
        const learning_plan *p = &ps->plans[i];
        if (i >= ps->plan_count) {
            /* Unused slots must be exactly zeroed. */
            static const learning_plan zero;
            if (memcmp(p, &zero, sizeof(zero)) != 0) return 0;
            continue;
        }
        if (!fixed_string_ok(p->target_word, sizeof(p->target_word), 0))
            return 0;
        if (p->step_count < 1 || p->step_count > MAX_PLAN_STEPS) return 0;
        if (p->current_step < 0 || p->current_step > p->step_count)
            return 0;
        if (p->step_offered != 0 && p->step_offered != 1) return 0;
        if (p->active != 0 && p->active != 1) return 0;
        if (!isfinite(p->priority) || p->priority < 0.0f ||
            p->priority > 1.0f)
            return 0;
        if (p->status < PLAN_ACTIVE || p->status > PLAN_CANCELLED) return 0;
        for (int s = 0; s < MAX_PLAN_STEPS; s++) {
            if (!fixed_string_ok(p->steps[s], sizeof(p->steps[s]),
                                 s >= p->step_count))
                return 0;
            if (s >= p->step_count && p->steps[s][0] != '\0') return 0;
        }
        if (p->status == PLAN_COMPLETED) {
            completed++;
            if (p->active || p->current_step != p->step_count) return 0;
        }
        if (p->status == PLAN_ACTIVE) {
            if (!p->active || p->current_step >= p->step_count) return 0;
        } else if (p->active) {
            return 0;
        }
        if (p->step_offered) {
            if (p->status != PLAN_ACTIVE || p->offer_token == 0 ||
                p->offer_token >= next_token)
                return 0;
        } else if (p->offer_token != 0) {
            return 0;
        }
    }
    if (completed != ps->plans_completed) return 0;

    const TaskExecutor *t = &ex->tasks;
    if (t->count > TASK_EXECUTOR_CAPACITY || t->next_id == 0) return 0;
    for (size_t i = 0; i < TASK_EXECUTOR_CAPACITY; i++) {
        const ExecTask *task = &t->tasks[i];
        if (i >= t->count) {
            static const ExecTask zero;
            if (memcmp(task, &zero, sizeof(zero)) != 0) return 0;
            continue;
        }
        if (task->id == 0 || task->id >= t->next_id) return 0;
        if (!fixed_string_ok(task->payload, sizeof(task->payload), 0))
            return 0;
        if (task->max_attempts == 0 || task->attempts > task->max_attempts)
            return 0;
        if (task->status < EXEC_TASK_QUEUED ||
            task->status > EXEC_TASK_CANCELLED)
            return 0;
        if (task->status == EXEC_TASK_RUNNING) return 0; /* transient */
        for (size_t j = 0; j < i; j++)
            if (t->tasks[j].id == task->id) return 0;
    }

    if (ex->outstanding) {
        if (ex->plan_index < 0 || ex->plan_index >= ps->plan_count)
            return 0;
        const learning_plan *p = &ps->plans[ex->plan_index];
        if (!p->step_offered || p->offer_token != ex->offer_token ||
            ex->offer_token == 0)
            return 0;
        const ExecTask *task = task_executor_get(t, ex->task_id);
        if (!task || task->status != EXEC_TASK_QUEUED) return 0;
        if (strcmp(task->payload, p->steps[p->current_step]) != 0) return 0;
    } else {
        if (ex->plan_index != -1 || ex->task_id != 0 ||
            ex->offer_token != 0)
            return 0;
        for (int i = 0; i < ps->plan_count; i++)
            if (ps->plans[i].step_offered) return 0;
    }
    return 1;
}

static void encode(Cursor *c, const planning_state *ps,
                   unsigned long long next_token,
                   const PlanningExecutor *ex) {
    put_u32(c, (uint32_t)ps->plan_count);
    put_u32(c, (uint32_t)ps->plans_completed);
    put_u64(c, (uint64_t)next_token);
    for (int i = 0; i < MAX_PLANS; i++) {
        const learning_plan *p = &ps->plans[i];
        put_fixed(c, p->target_word, sizeof(p->target_word));
        for (int s = 0; s < MAX_PLAN_STEPS; s++)
            put_fixed(c, p->steps[s], sizeof(p->steps[s]));
        put_i32(c, p->step_count);
        put_i32(c, p->current_step);
        put_i32(c, p->step_offered);
        put_u64(c, (uint64_t)p->offer_token);
        put_i32(c, p->active);
        uint32_t bits;
        memcpy(&bits, &p->priority, sizeof(bits));
        put_u32(c, bits);
        put_i32(c, (int32_t)p->status);
    }
    put_i32(c, ex->plan_index);
    put_u32(c, ex->task_id);
    put_u64(c, (uint64_t)ex->offer_token);
    put_u32(c, ex->outstanding ? 1u : 0u);
    put_u32(c, (uint32_t)ex->tasks.count);
    put_u32(c, ex->tasks.next_id);
    put_u64(c, ex->tasks.rejected);
    for (int i = 0; i < TASK_EXECUTOR_CAPACITY; i++) {
        const ExecTask *task = &ex->tasks.tasks[i];
        put_u32(c, task->id);
        put_fixed(c, task->payload, sizeof(task->payload));
        put_u64(c, task->deadline_ms);
        put_u32(c, task->attempts);
        put_u32(c, task->max_attempts);
        put_i32(c, (int32_t)task->status);
        put_i32(c, task->last_result);
    }
}

static void decode(Cursor *c, planning_state *ps,
                   unsigned long long *next_token, PlanningExecutor *ex) {
    memset(ps, 0, sizeof(*ps));
    memset(ex, 0, sizeof(*ex));
    ps->plan_count = (int)get_u32(c);
    ps->plans_completed = (int)get_u32(c);
    *next_token = (unsigned long long)get_u64(c);
    for (int i = 0; i < MAX_PLANS; i++) {
        learning_plan *p = &ps->plans[i];
        get_bytes(c, p->target_word, sizeof(p->target_word));
        for (int s = 0; s < MAX_PLAN_STEPS; s++)
            get_bytes(c, p->steps[s], sizeof(p->steps[s]));
        p->step_count = get_i32(c);
        p->current_step = get_i32(c);
        p->step_offered = get_i32(c);
        p->offer_token = (unsigned long long)get_u64(c);
        p->active = get_i32(c);
        uint32_t bits = get_u32(c);
        memcpy(&p->priority, &bits, sizeof(bits));
        p->status = (PlanningStatus)get_i32(c);
    }
    ex->plan_index = get_i32(c);
    ex->task_id = get_u32(c);
    ex->offer_token = (unsigned long long)get_u64(c);
    uint32_t outstanding = get_u32(c);
    if (outstanding > 1) c->ok = 0;
    ex->outstanding = outstanding == 1;
    ex->tasks.count = get_u32(c);
    ex->tasks.next_id = get_u32(c);
    ex->tasks.rejected = get_u64(c);
    for (int i = 0; i < TASK_EXECUTOR_CAPACITY; i++) {
        ExecTask *task = &ex->tasks.tasks[i];
        task->id = get_u32(c);
        get_bytes(c, task->payload, sizeof(task->payload));
        task->deadline_ms = get_u64(c);
        task->attempts = get_u32(c);
        task->max_attempts = get_u32(c);
        task->status = (ExecTaskStatus)get_i32(c);
        task->last_result = get_i32(c);
    }
}

int plan_persistence_save(const PlanningExecutor *executor,
                          const char *path) {
    if (!executor || !path || !path[0]) return -1;
    planning_state *ps = planning_get();
    unsigned long long next_token = planning_next_offer_token();
    if (!state_consistent(ps, next_token, executor)) return -1;

    unsigned char *payload = malloc(PAYLOAD_BYTES);
    if (!payload) return -1;
    Cursor c = {payload, 0, PAYLOAD_BYTES, 1};
    encode(&c, ps, next_token, executor);
    if (!c.ok || c.pos != PAYLOAD_BYTES) { free(payload); return -1; }

    size_t path_len = strlen(path);
    char *tmp = malloc(path_len + 5);
    if (!tmp) { free(payload); return -1; }
    memcpy(tmp, path, path_len);
    memcpy(tmp + path_len, ".tmp", 5);

    int rc = -1;
    FILE *f = agi_open_private_temp(tmp);
    if (f) {
        unsigned char header[HEADER_BYTES];
        Cursor h = {header, 0, sizeof(header), 1};
        put_bytes(&h, PLAN_PERSISTENCE_MAGIC, 7);
        put_u32(&h, PLAN_PERSISTENCE_VERSION);
        put_u32(&h, (uint32_t)PAYLOAD_BYTES);
        put_u32(&h, fnv1a(payload, PAYLOAD_BYTES));
        if (h.ok && fwrite(header, 1, sizeof(header), f) == sizeof(header) &&
            fwrite(payload, 1, PAYLOAD_BYTES, f) == PAYLOAD_BYTES &&
            fflush(f) == 0) {
#ifdef _WIN32
            if (_commit(_fileno(f)) == 0) rc = 0;
#else
            if (fsync(fileno(f)) == 0) rc = 0;
#endif
        }
        if (fclose(f) != 0) rc = -1;
        if (rc == 0 && rename(tmp, path) != 0) rc = -1;
        if (rc != 0) remove(tmp);
    }
    free(tmp);
    free(payload);
    return rc;
}

int plan_persistence_load(PlanningExecutor *executor, const char *path) {
    if (!executor || !path || !path[0]) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return errno == ENOENT ? 1 : -1;

    int rc = -1;
    unsigned char *payload = NULL;
    unsigned char header[HEADER_BYTES];
    if (fread(header, 1, sizeof(header), f) != sizeof(header)) goto done;
    if (memcmp(header, PLAN_PERSISTENCE_MAGIC, 7) != 0) goto done;
    {
        Cursor h = {header, 7, sizeof(header), 1};
        uint32_t version = get_u32(&h);
        uint32_t length = get_u32(&h);
        uint32_t checksum = get_u32(&h);
        if (!h.ok || version != PLAN_PERSISTENCE_VERSION ||
            length != PAYLOAD_BYTES)
            goto done;
        payload = malloc(PAYLOAD_BYTES);
        if (!payload) goto done;
        if (fread(payload, 1, PAYLOAD_BYTES, f) != PAYLOAD_BYTES) goto done;
        if (fgetc(f) != EOF) goto done; /* trailing bytes: corrupt */
        if (fnv1a(payload, PAYLOAD_BYTES) != checksum) goto done;
    }
    {
        planning_state candidate;
        PlanningExecutor candidate_ex;
        unsigned long long next_token = 0;
        Cursor c = {payload, 0, PAYLOAD_BYTES, 1};
        decode(&c, &candidate, &next_token, &candidate_ex);
        if (!c.ok || c.pos != PAYLOAD_BYTES) goto done;
        if (!state_consistent(&candidate, next_token, &candidate_ex))
            goto done;
        /* Fully validated: replace live state exactly. */
        *planning_get() = candidate;
        if (planning_restore_next_offer_token(next_token) != 0) goto done;
        *executor = candidate_ex;
        rc = 0;
    }
done:
    free(payload);
    fclose(f);
    return rc;
}
