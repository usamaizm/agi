#ifndef AUDIT_LOG_H
#define AUDIT_LOG_H

#include "module.h"

#define AUDIT_LOG_MAX_RECORDS 128
#define AUDIT_LOG_TEXT_MAX 128

typedef struct {
    int id;
    char source[32];
    char action[AUDIT_LOG_TEXT_MAX];
    char result[AUDIT_LOG_TEXT_MAX];
    long timestamp;
} AuditLogRecord;

typedef struct {
    AuditLogRecord records[AUDIT_LOG_MAX_RECORDS];
    int record_count;
    int next_id;
    int dropped;
} AuditLogState;

void audit_log_init(void* state);
void audit_log_run(void* state);
void audit_log_cleanup(void* state);

int audit_log_record(AuditLogState* al, const char* source, const char* action, const char* result);
const AuditLogRecord* audit_log_latest(AuditLogState* al);
int audit_log_count(AuditLogState* al);

AuditLogState* audit_log_module_state(void);
Module* audit_log_module(void);

#endif
