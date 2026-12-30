#ifndef LEARN_H
#define LEARN_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_LEARNED 64
#define MAX_TEACHERS 8

typedef struct {
    char concept[48];
    float strength;
    time_t learned_at;
    int times_recalled;
} LearnedItem;

typedef struct {
    char teacher[32];
    float trust;
    time_t last_lesson;
} Teacher;

typedef struct {
    LearnedItem learned[MAX_LEARNED];
    int learned_count;
    Teacher teachers[MAX_TEACHERS];
    int teacher_count;
    float learning_rate;
    float retention_rate;
    time_t last_learn;
} LearnState;

void learn_init(void* state);
void learn_run(void* state);
void learn_cleanup(void* state);

int learn_add(LearnState* l, const char* concept, float strength);
int learn_recall(LearnState* l, const char* concept);
int learn_add_teacher(LearnState* l, const char* name, float trust);
int learn_from_teacher(LearnState* l, const char* teacher, const char* concept);

/* Binary MSG_NOTIFY payload: a totals-only assertion against
 * the live learn module state. Every field must match
 * current state exactly (last_concept/last_teacher are the
 * most recently added entries, zero-padded, empty when the
 * table is empty); a report claiming different totals
 * rejects untouched, and validating a report never applies
 * retention decay. Concepts and teachers change only
 * through the explicit learn_* paths. */
typedef struct {
    int64_t learned_count;
    int64_t teacher_count;
    int64_t total_recalls;
    float learning_rate;
    float retention_rate;
    char last_concept[48];
    char last_teacher[32];
} LearnReportMsg;

/* Real handler (dummy-handler tranche 44): MSG_NOTIFY
 * LearnReportMsg validates the producer-reported totals.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int learn_handle_message(const Message* msg);

/* Handler deepening tranche 2: MSG_REQUEST command envelope.
 * ADD_CONCEPT/RECALL/ADD_TEACHER/LEARN_FROM_TEACHER invoke the
 * explicit learn_* paths; RECALL replies with the concept index
 * and recall count. Remote-origin commands reject; MSG_NOTIFY
 * report-sync retained. */
typedef enum { LEARN_COMMAND_ADD_CONCEPT = 1, LEARN_COMMAND_RECALL,
               LEARN_COMMAND_ADD_TEACHER, LEARN_COMMAND_FROM_TEACHER } LearnCommand;
typedef struct {
    int command;
    float value;       /* strength (ADD_CONCEPT) / trust (ADD_TEACHER) */
    char text[48];     /* concept */
    char text2[32];    /* teacher */
} LearnCommandMsg;
typedef struct {
    int command;
    int result;        /* concept index for RECALL, else 1 on success */
    int64_t value;     /* times_recalled / learned_count */
    float value_f;
    char text[64];
} LearnCommandReplyMsg;

LearnState* learn_module_state(void);
Module* learn_module(void);

#endif
