#ifndef AUTONOMOUS_H
#define AUTONOMOUS_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Explicit start: records the declared source directory
 * and arms the cycle loop for the caller's file list.
 * Cleanup disarms and clears every recorded total. */
void autonomous_init(void* state);
void autonomous_run(void* state);
void autonomous_cleanup(void* state);

/* Append a filename exactly; oversize and duplicate names
 * reject instead of truncating into a collision. */
int autonomous_add_file(AutonomousState* as, const char* filename);
int autonomous_run_cycle(AutonomousState* as);
void autonomous_stop(AutonomousState* as);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * filename exactly with source/cursor/total assertions.
 * Text fields are zero-padded and message-bounded (longer
 * names remain recordable via autonomous_add_file); an
 * empty filename is a totals-only report. A report
 * claiming running=1 rejects: nothing is started, read, or
 * perceived by message, and the explicit running flag is
 * untouched. */
typedef struct {
    char filename[96];
    char source_dir[96];
    int32_t current_file;
    int32_t cycle_count;
    int32_t total_lines_read;
    int32_t total_cycles_run;
    int32_t running;
} AutonomousReportMsg;

/* Real handler (dummy-handler tranche 40): MSG_NOTIFY
 * AutonomousReportMsg appends the producer-reported
 * filename exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
#define AUTONOMOUS_CMD_MAGIC 0x41555431u
typedef enum { AUTONOMOUS_CMD_ADD_FILE=1, AUTONOMOUS_CMD_STOP=2 } AutonomousCmdOp;
typedef struct { uint32_t magic; int32_t op; char filename[96]; } AutonomousCmdMsg;
/* Tranche 5: MSG_REQUEST add-file/stop only. Nothing is started or read
 * by message; explicit autonomous_init/run remain the start path. */
int autonomous_handle_message(const Message* msg);

AutonomousState* autonomous_module_state(void);
Module* autonomous_module(void);

#endif
