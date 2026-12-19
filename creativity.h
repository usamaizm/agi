#ifndef CREATIVITY_H
#define CREATIVITY_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_IDEAS 32
#define MAX_CREATIVE_ASSOCIATIONS 16

typedef enum {
    CREATIVE_NONE = 0,
    CREATIVE_DIVERGENT,
    CREATIVE_CONVERGENT,
    CREATIVE_TRANSFORMATIONAL
} CreativeMode;

typedef struct {
    char idea[64];
    float quality;  /* -1 = unreported */
    float novelty;  /* -1 = unreported */
    int developed;
    time_t created_at;
} Idea;

typedef struct {
    char from[32];
    char to[32];
    float strength;
} Association;

typedef struct {
    Idea ideas[MAX_IDEAS];
    int idea_count;
    Association associations[MAX_CREATIVE_ASSOCIATIONS];
    int association_count;
    CreativeMode mode;
    float creativity_level;
    int brainstorming;
} CreativityState;

void creativity_init(void* state);
void creativity_run(void* state);
void creativity_cleanup(void* state);

/* Appends exactly; an idea that does not fit whole or a
 * duplicate rejects instead of truncating or shadowing.
 * Quality and novelty stay unreported (-1), never
 * invented at 0.5. */
int creativity_add_idea(CreativityState* c, const char* idea);
/* Appends exactly; endpoints that do not fit whole, a
 * duplicate pair, or a strength outside finite 0..1
 * reject. */
int creativity_associate(CreativityState* c, const char* from, const char* to, float strength);
/* Records a valid mode exactly; an out-of-enum mode
 * records nothing. */
void creativity_set_mode(CreativityState* c, CreativeMode mode);
/* Marks a recorded idea developed and returns it; its
 * quality is left exactly as reported, never replaced
 * with the creativity level. NULL when unknown. */
char* creativity_develop(CreativityState* c, const char* idea);

/* Binary MSG_NOTIFY payload: one producer-reported idea
 * appended exactly, with mode/level/brainstorming totals
 * recorded exactly; nothing is created or developed by
 * message and associations are untouched. An empty idea
 * reports the totals only, with a zero idea descriptor.
 * quality/novelty are -1 (unreported) or finite 0..1,
 * developed and brainstorming exactly 0/1, created_at
 * >= 0 (0 = unreported), mode in enum range, level
 * finite 0..1. */
typedef struct {
    char idea[64];            /* zero-padded */
    float quality;            /* -1 or finite 0..1 */
    float novelty;            /* -1 or finite 0..1 */
    int32_t developed;        /* exactly 0/1 */
    int64_t created_at;       /* >= 0 */
    int32_t mode;             /* CreativeMode range */
    float creativity_level;   /* finite 0..1 */
    int32_t brainstorming;    /* exactly 0/1 */
} CreativityReportMsg;

/* Real handler (dummy-handler tranche 36): MSG_NOTIFY
 * CreativityReportMsg appends the producer-reported idea
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int creativity_handle_message(const Message* msg);

CreativityState* creativity_module_state(void);
Module* creativity_module(void);

#endif
