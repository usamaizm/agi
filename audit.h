#ifndef AUDIT_H
#define AUDIT_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Record one reported action exactly; returns its id or -1.
 * Empty or over-long fields reject instead of truncating into
 * a different record. A full table counts the drop. */
int audit_record(AuditState* al, const char* source, const char* action, const char* result);
const AuditRecord* audit_latest(AuditState* al);
int audit_count(AuditState* al);

/* Binary MSG_NOTIFY payload for audit_handle_message. */
typedef struct {
    char source[32];    /* nonempty, zero-padded */
    char action[96];    /* nonempty, zero-padded */
    char result[96];    /* nonempty, zero-padded */
    int64_t timestamp;  /* >= 0, producer-reported seconds */
} AuditMsg;

/* Real handler (dummy-handler tranche 10): MSG_NOTIFY AuditMsg
 * appends the record exactly with its producer timestamp; a
 * full table rejects with state (including dropped) untouched.
 * Unknown types and malformed payloads reject (-1). */
int audit_handle_message(const Message* msg);

AuditState* audit_module_state(void);
Module* audit_module(void);

#endif
