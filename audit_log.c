#include "audit_log.h"
#include "context.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

static AuditLogState state = {0};

void audit_log_init(void* state_ptr) {
    AuditLogState* al = (AuditLogState*)state_ptr;
    if (!al) return;
    memset(al, 0, sizeof(AuditLogState));
    al->next_id = 1;
}

void audit_log_run(void* state_ptr) {
    AuditLogState* al = (AuditLogState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!al || !ctx) return;
    if (al->record_count > 0 && rand() % 100 < 10) {
        emit_action(ctx, ACTION_REWARD, 0.01f, 0);
    }
}

void audit_log_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int audit_log_record(AuditLogState* al, const char* source, const char* action, const char* result) {
    if (!al || !source || !action || !result) return -1;
    if (al->record_count >= AUDIT_LOG_MAX_RECORDS) {
        al->dropped++;
        return -1;
    }
    AuditLogRecord* r = &al->records[al->record_count++];
    r->id = al->next_id++;
    strncpy(r->source, source, sizeof(r->source) - 1);
    r->source[sizeof(r->source) - 1] = '\0';
    strncpy(r->action, action, sizeof(r->action) - 1);
    r->action[sizeof(r->action) - 1] = '\0';
    strncpy(r->result, result, sizeof(r->result) - 1);
    r->result[sizeof(r->result) - 1] = '\0';
    r->timestamp = time(NULL);
    return r->id;
}

const AuditLogRecord* audit_log_latest(AuditLogState* al) {
    if (!al || al->record_count == 0) return NULL;
    return &al->records[al->record_count - 1];
}

int audit_log_count(AuditLogState* al) {
    return al ? al->record_count : 0;
}

AuditLogState* audit_log_module_state(void) {
    return &state;
}

Module* audit_log_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "audit_log", &state, audit_log_init, audit_log_run, audit_log_cleanup);
    }
    return &m;
}
