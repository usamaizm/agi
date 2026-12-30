#include "autonomous.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include "cognition.h"
#include "memory_safety.h"

#include <stdio.h>
#include <string.h>

static AutonomousState auto_state = {0};

static int autonomous_field(const char* field, size_t size,
                            int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int autonomous_counts_valid(const AutonomousState* as) {
    return as->file_count >= 0 &&
           as->file_count <= AUTO_MAX_FILES &&
           as->current_file >= 0 &&
           as->current_file <= as->file_count &&
           as->cycle_count >= 0 &&
           as->total_lines_read >= 0 &&
           as->total_cycles_run >= 0 &&
           (as->running == 0 || as->running == 1);
}

void autonomous_init(void* state) {
    AutonomousState* as = (AutonomousState*)state;
    if (!as) return;
    memset(as, 0, sizeof(*as));
    safe_strcpy(as->source_dir, AUTO_SOURCE_DIR,
                sizeof(as->source_dir));
    as->running = 1;
}

void autonomous_run(void* state) {
    AutonomousState* as = (AutonomousState*)state;
    if (!as || !as->running) return;
    autonomous_run_cycle(as);
}

void autonomous_cleanup(void* state) {
    AutonomousState* as = (AutonomousState*)state;
    if (!as) return;
    memset(as, 0, sizeof(*as));
}

int autonomous_add_file(AutonomousState* as,
                        const char* filename) {
    if (!as || !filename || filename[0] == '\0' ||
        strlen(filename) >= AUTO_MAX_LINE ||
        as->file_count >= AUTO_MAX_FILES ||
        !autonomous_counts_valid(as)) {
        return -1;
    }
    for (int i = 0; i < as->file_count; i++) {
        if (strcmp(as->filenames[i], filename) == 0) return -1;
    }
    safe_strcpy(as->filenames[as->file_count], filename,
                sizeof(as->filenames[as->file_count]));
    return as->file_count++;
}

int autonomous_run_cycle(AutonomousState* as) {
    if (!as || !as->running ||
        !autonomous_counts_valid(as)) {
        return -1;
    }

    Cognition* cog = cognition_module_state();
    if (!cog) return -1;

    if (as->current_file >= as->file_count) {
        as->running = 0;
        return 0;
    }

    FILE* f = fopen(as->filenames[as->current_file], "r");
    if (!f) {
        as->current_file++;
        return 0;
    }

    char line[AUTO_MAX_LINE];
    while (fgets(line, sizeof(line), f) && as->running) {
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#') continue;

        cognition_perceive(cog, line);
        for (int i = 0; i < AUTO_CYCLES_PER_FILE && as->running;
             i++) {
            cognition_cycle(cog);
            as->total_cycles_run++;
        }
        as->total_lines_read++;
    }

    fclose(f);
    as->current_file++;
    return 1;
}

void autonomous_stop(AutonomousState* as) {
    if (as) as->running = 0;
}

static int autonomous_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(AutonomousCmdMsg)) return -1;
    AutonomousCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != AUTONOMOUS_CMD_MAGIC) return -1;
    int result = -1; const char* text = NULL;
    if (p.op == AUTONOMOUS_CMD_ADD_FILE) {
        if (memchr(p.filename,0,sizeof p.filename) && p.filename[0]) {
            result = autonomous_add_file(&auto_state, p.filename) >= 0 ? 0 : -1;
            if (result == 0) text = p.filename;
        }
    } else if (p.op == AUTONOMOUS_CMD_STOP) {
        autonomous_stop(&auto_state); result = 0;
    }
    proto_reply_module("autonomous", msg, p.op, result, 0, 0, text);
    return result;
}
int autonomous_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return autonomous_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AutonomousReportMsg)) {
        return -1;
    }
    AutonomousReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.filename[0] == '\0';
    int new_file_count = auto_state.file_count +
        (totals_only ? 0 : 1);
    if (!autonomous_field(payload.filename,
                          sizeof(payload.filename), 1) ||
        !autonomous_field(payload.source_dir,
                          sizeof(payload.source_dir), 0) ||
        payload.running != 0 ||
        payload.current_file < 0 ||
        payload.current_file > new_file_count ||
        payload.cycle_count < 0 ||
        payload.total_lines_read < 0 ||
        payload.total_cycles_run < 0 ||
        !autonomous_counts_valid(&auto_state)) {
        return -1;
    }
    if (!totals_only) {
        if (auto_state.file_count >= AUTO_MAX_FILES) return -1;
        for (int i = 0; i < auto_state.file_count; i++) {
            if (strcmp(auto_state.filenames[i],
                       payload.filename) == 0) {
                return -1;
            }
        }
        memset(auto_state.filenames[auto_state.file_count], 0,
               AUTO_MAX_LINE);
        safe_strcpy(auto_state.filenames[auto_state.file_count],
                    payload.filename,
                    sizeof(auto_state.filenames[0]));
        auto_state.file_count++;
    }
    memset(auto_state.source_dir, 0, sizeof(auto_state.source_dir));
    safe_strcpy(auto_state.source_dir, payload.source_dir,
                sizeof(auto_state.source_dir));
    auto_state.current_file = payload.current_file;
    auto_state.cycle_count = payload.cycle_count;
    auto_state.total_lines_read = payload.total_lines_read;
    auto_state.total_cycles_run = payload.total_cycles_run;
    /* running is explicit-only and untouched by message. */
    return 0;
}

AutonomousState* autonomous_module_state(void) {
    return &auto_state;
}

Module* autonomous_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "autonomous", &auto_state,
                      autonomous_init, autonomous_run,
                      autonomous_cleanup);
    }
    return &m;
}
