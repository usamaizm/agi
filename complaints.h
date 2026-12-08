#ifndef COMPLAINTS_H
#define COMPLAINTS_H

#include "module.h"
#include <time.h>

#define MAX_COMPLAINTS 32
#define MAX_COMPLAINT_LENGTH 256

typedef struct {
    char text[MAX_COMPLAINT_LENGTH];
    int severity; // 1-5 scale
    time_t timestamp;
    int resolved;
} Complaint;

typedef struct {
    Complaint complaints[MAX_COMPLAINTS];
    int complaint_count;
    int unresolved_count;
} ComplaintsState;

void complaints_init(void* state);
void complaints_run(void* state);
void complaints_cleanup(void* state);

int complaints_add(ComplaintsState* cs, const char* text, int severity);
int complaints_resolve(ComplaintsState* cs, int index);
const Complaint* complaints_get_latest(ComplaintsState* cs);
void complaints_list_unresolved(ComplaintsState* cs);

ComplaintsState* complaints_module_state(void);
Module* complaints_module(void);

#endif