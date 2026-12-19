#include "run.h"

#include <limits.h>
#include <string.h>
#include <time.h>

static RunState run_state;

static int run_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int run_find(RunState* r, const char* task_name) {
    if (!r || !task_name || r->task_count < 0 ||
        r->task_count > MAX_RUN_TASKS) {
        return 0;
    }
    for (int i = 0; i < r->task_count; i++) {
        if (strcmp(r->tasks[i].task_name, task_name) == 0) return 1;
    }
    return 0;
}

void run_init(void* state) {
    RunState* r = (RunState*)state;
    if (!r) return;
    /* No invented demo tasks: an unconfigured runner is empty
     * until a producer schedules or reports tasks. */
    memset(r, 0, sizeof(RunState));
    r->current_task = -1;
}

int run_schedule(RunState* r, const char* task_name, int module_id,
                 int priority) {
    if (!r || !task_name || !task_name[0] ||
        strlen(task_name) >= 32 || module_id < 0 || priority < 0 ||
        r->task_count < 0 || r->task_count >= MAX_RUN_TASKS ||
        run_find(r, task_name)) {
        return -1; /* never truncates into a collision */
    }
    RunTask* t = &r->tasks[r->task_count];
    memset(t, 0, sizeof(*t));
    memcpy(t->task_name, task_name, strlen(task_name) + 1);
    t->module_id = module_id;
    t->priority = priority;
    t->status = 0;
    t->start_time = 0;
    t->duration = 0;
    r->last_schedule = time(NULL);
    return r->task_count++;
}

/*
 * No task executor is registered in this runtime. Refuse
 * execution rather than fabricating a successful completion
 * or a synthetic duration.
 */
int run_execute(RunState* r, int task_id) {
    if (!r || task_id < 0 || task_id >= r->task_count) return -1;
    return -1;
}

int run_cancel(RunState* r, int task_id) {
    if (!r || r->task_count < 0 || r->task_count > MAX_RUN_TASKS ||
        task_id < 0 || task_id >= r->task_count ||
        (r->tasks[task_id].status != 0 &&
         r->tasks[task_id].status != 1)) {
        return -1;
    }
    r->tasks[task_id].status = 3;
    if (r->current_task == task_id) r->current_task = -1;
    return 0;
}

/* Scheduling metadata is safe to maintain; execution requires
 * a real adapter. Ticking executes nothing. */
void run_run(void* state) {
    (void)state;
}

void run_cleanup(void* state) {
    run_init(state);
}

int run_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(RunReportMsg)) {
        return -1;
    }
    RunReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!run_padded(payload.task_name, sizeof(payload.task_name)) ||
        payload.module_id < 0 || payload.priority < 0 ||
        payload.status < 0 || payload.status > 3 ||
        payload.start_time < 0 || payload.duration < 0 ||
        payload.duration > LONG_MAX ||
        (payload.status == 0 &&
         (payload.start_time != 0 || payload.duration != 0)) ||
        run_state.task_count < 0 ||
        run_state.task_count >= MAX_RUN_TASKS ||
        run_find(&run_state, payload.task_name)) {
        return -1;
    }
    RunTask* t = &run_state.tasks[run_state.task_count++];
    memset(t, 0, sizeof(*t));
    memcpy(t->task_name, payload.task_name, sizeof(t->task_name));
    t->module_id = payload.module_id;
    t->priority = payload.priority;
    t->status = payload.status;
    t->start_time = (time_t)payload.start_time;
    t->duration = (long)payload.duration;
    return 0;
}

RunState* run_module_state(void) {
    return &run_state;
}

Module* run_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "run", &run_state, run_init, run_run,
                      run_cleanup);
    }
    return &m;
}
