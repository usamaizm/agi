#ifndef AUTONOMOUS_H
#define AUTONOMOUS_H

#include "module.h"

#define AUTO_MAX_FILES 64
#define AUTO_MAX_LINE 256
#define AUTO_SOURCE_DIR "autonomous_input"
#define AUTO_CYCLES_PER_FILE 10

typedef struct {
    char filenames[AUTO_MAX_FILES][AUTO_MAX_LINE];
    int file_count;
    int current_file;
    int cycle_count;
    int total_lines_read;
    int total_cycles_run;
    char source_dir[AUTO_MAX_LINE];
    int running;
} AutonomousState;

void autonomous_init(void* state);
void autonomous_run(void* state);
void autonomous_cleanup(void* state);

int autonomous_add_file(AutonomousState* as, const char* filename);
int autonomous_run_cycle(AutonomousState* as);
void autonomous_stop(AutonomousState* as);

AutonomousState* autonomous_module_state(void);
Module* autonomous_module(void);

#endif
