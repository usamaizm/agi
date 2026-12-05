#include "compiling.h"
#include <time.h>

static const char* stage_names[] = {
    "idle", "lexing", "parsing", "analysis", "codegen", "optimizing", "complete"
};

void compiling_init(void* state) {
    CompilingState* cs = (CompilingState*)state;
    cs->current_stage = 0;
    cs->stage_progress = 0;
    cs->total_stages = 6;
    cs->started_at = 0;
    cs->error_halt = 0;
}

void compiling_run(void* state) {
    CompilingState* cs = (CompilingState*)state;
    if (cs->current_stage == 0) return;
    if (cs->error_halt) return;
    if (cs->current_stage < cs->total_stages) {
        compiling_advance(cs);
    }
}

void compiling_cleanup(void* state) {
    (void)state;
}

void compiling_begin(CompilingState* cs) {
    if (!cs) return;
    cs->current_stage = 1;
    cs->stage_progress = 0;
    cs->error_halt = 0;
    cs->started_at = (long)time(NULL);
}

void compiling_advance(CompilingState* cs) {
    if (!cs) return;
    if (cs->current_stage >= cs->total_stages) return;
    cs->stage_progress = 0;
    cs->current_stage++;
}

const char* compiling_get_stage_name(CompilingState* cs) {
    if (!cs) return "unknown";
    int idx = cs->current_stage;
    if (idx < 0 || idx > cs->total_stages) return "unknown";
    return stage_names[idx];
}

static CompilingState state = {0};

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
