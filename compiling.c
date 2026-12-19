#include "compiling.h"
#include <string.h>
#include <time.h>

static CompilingState state = {0};

static const char* stage_names[] = {
    "idle", "lexing", "parsing", "analysis", "codegen", "optimizing", "complete"
};

void compiling_init(void* state_ptr) {
    /* Invents no stage total. */
    if (state_ptr) memset(state_ptr, 0, sizeof(CompilingState));
}

void compiling_run(void* state_ptr) {
    /* Ticking advances no stage. */
    (void)state_ptr;
}

void compiling_cleanup(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(CompilingState));
}

void compiling_begin(CompilingState* cs) {
    if (!cs || cs->total_stages <= 0) return;
    cs->current_stage = 1;
    cs->stage_progress = 0;
    cs->error_halt = 0;
    cs->started_at = (long)time(NULL);
}

void compiling_advance(CompilingState* cs) {
    if (!cs || cs->error_halt || cs->current_stage < 1 ||
        cs->current_stage >= cs->total_stages) {
        return;
    }
    cs->stage_progress = 0;
    cs->current_stage++;
}

const char* compiling_get_stage_name(CompilingState* cs) {
    if (!cs || cs->current_stage < 0 ||
        cs->current_stage > cs->total_stages) {
        return "unknown";
    }
    if (cs->current_stage == 0) return "idle";
    if (cs->total_stages == 6) return stage_names[cs->current_stage];
    if (cs->current_stage == cs->total_stages) return "complete";
    return "unknown";
}

int compiling_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CompilingReportMsg)) {
        return -1;
    }
    CompilingReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.total_stages < 0 || payload.current_stage < 0 ||
        payload.current_stage > payload.total_stages ||
        payload.stage_progress < 0 || payload.stage_progress > 100 ||
        (payload.error_halt != 0 && payload.error_halt != 1) ||
        payload.started_at < 0 ||
        (payload.current_stage == 0 &&
         (payload.stage_progress != 0 || payload.error_halt != 0 ||
          payload.started_at != 0))) {
        return -1;
    }
    memset(&state, 0, sizeof(state));
    state.current_stage = payload.current_stage;
    state.stage_progress = payload.stage_progress;
    state.total_stages = payload.total_stages;
    state.error_halt = payload.error_halt;
    state.started_at = (long)payload.started_at;
    return 0;
}

CompilingState* compiling_module_state(void) {
    return &state;
}

Module* compiling_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compiling", &state, compiling_init, compiling_run, compiling_cleanup);
    }
    return &m;
}
