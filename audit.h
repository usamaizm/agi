#ifndef AUDIT_H
#define AUDIT_H

#include "module.h"
#include <time.h>

#define AUDIT_MAX_RECORDS 128
#define AUDIT_TEXT_MAX 128

typedef struct {
    int id;
    char source[32];
    char action[AUDIT_TEXT_MAX];
    char result[AUDIT_TEXT_MAX];
    time_t timestamp;
} AuditRecord;

typedef struct {
    AuditRecord records[AUDIT_MAX_RECORDS];
    int record_count;
    int next_id;
    int dropped;
} AuditState;

void audit_init(void* state);
void audit_run(void* state);
void audit_cleanup(void* state);

int audit_record(AuditState* al, const char* source, const char* action, const char* result);
const AuditRecord* audit_latest(AuditState* al);
int audit_count(AuditState* al);

AuditState* audit_module_state(void);
Module* audit_module(void);

#endif
