#include "autonomous.h"
#include "cognition.h"
#include "context.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>

static AutonomousState auto_state = {0};

void autonomous_init(void* state) {
    AutonomousState* as = (AutonomousState*)state;
    if (!as) return;
    memset(as, 0, sizeof(AutonomousState));
    safe_strcpy(as->source_dir, AUTO_SOURCE_DIR, sizeof(as->source_dir));
    as->running = 1;
}

void autonomous_run(void* state) {
    AutonomousState* as = (AutonomousState*)state;
    if (!as || !as->running) return;
    autonomous_run_cycle(as);
}

void autonomous_cleanup(void* state) {
    AutonomousState* as = (AutonomousState*)state;
    if (as) {
        printf("[Autonomous] Processed %d lines across %d files, %d cognition cycles\n",
               as->total_lines_read, as->file_count, as->total_cycles_run);
    }
}

int autonomous_add_file(AutonomousState* as, const char* filename) {
    if (!as || !filename || as->file_count >= AUTO_MAX_FILES) return -1;
    safe_strcpy(as->filenames[as->file_count], filename, AUTO_MAX_LINE);
    as->file_count++;
    return as->file_count - 1;
}

int autonomous_run_cycle(AutonomousState* as) {
    if (!as || !as->running) return -1;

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

    int lines_this_file = 0;
    char line[AUTO_MAX_LINE];

    while (fgets(line, sizeof(line), f) && as->running) {
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#') continue;

        cognition_perceive(cog, line);
        for (int i = 0; i < AUTO_CYCLES_PER_FILE && as->running; i++) {
            cognition_cycle(cog);
            as->total_cycles_run++;
        }
        as->total_lines_read++;
        lines_this_file++;
    }

    fclose(f);
    printf("[Autonomous] Processed '%s': %d lines, %d cognition cycles\n",
           as->filenames[as->current_file], lines_this_file, as->total_cycles_run);
    as->current_file++;
    return 1;
}

void autonomous_stop(AutonomousState* as) {
    if (as) as->running = 0;
}

AutonomousState* autonomous_module_state(void) {
    return &auto_state;
}

Module* autonomous_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "autonomous", &auto_state, autonomous_init, autonomous_run, autonomous_cleanup);
    }
    return &m;
}
