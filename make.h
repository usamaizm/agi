#ifndef MAKE_H
#define MAKE_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_MAKE_TARGETS 16
#define MAX_BUILD_RULES 8

typedef struct {
    char name[32];
    char recipe[128];
    char dependencies[64];
    int is_built;
    time_t last_build;
} MakeTarget;

typedef struct {
    MakeTarget targets[MAX_MAKE_TARGETS];
    int target_count;
    char current_target[32];
    int verbose;
    time_t last_build_time;
} MakeState;

void make_init(void* state);
void make_run(void* state);
void make_cleanup(void* state);

/* Records a target exactly; builds nothing. Name nonempty and
 * unique, recipe/dependencies recorded whole (empty =
 * unreported, never truncated). */
int make_add_target(MakeState* m, const char* name, const char* recipe, const char* deps);
/* Returns -1 until a real build-command adapter is configured. */
int make_build(MakeState* m, const char* target);
void make_clean(MakeState* m);

/* Binary MSG_NOTIFY payload: one producer-reported target,
 * appended exactly; nothing is built by message. name nonempty
 * zero-padded, recipe/dependencies zero-padded (empty =
 * unreported), is_built exactly 0 or 1, last_build >= 0 as
 * reported (0 = unreported). A duplicate name rejects.
 * current_target/verbose/last_build_time are untouched. */
typedef struct {
    char name[32];          /* zero-padded */
    char recipe[128];       /* zero-padded */
    char dependencies[64];  /* zero-padded */
    int32_t is_built;       /* exactly 0 or 1 */
    int64_t last_build;     /* >= 0 */
} MakeReportMsg;

/* Real handler (dummy-handler tranche 31): MSG_NOTIFY
 * MakeReportMsg appends the producer-reported target exactly.
 * Unknown types and malformed payloads reject (-1) with state
 * untouched. */
int make_handle_message(const Message* msg);

MakeState* make_module_state(void);
Module* make_module(void);

#endif
