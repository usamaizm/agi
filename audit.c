#include "audit.h"
#include <limits.h>
#include <string.h>
#include <time.h>

static AuditState state = {0};

void audit_init(void* state_ptr) {
    AuditState* al = (AuditState*)state_ptr;
    if (!al) return;
    memset(al, 0, sizeof(AuditState));
    al->next_id = 1;
}

void audit_run(void* state_ptr) {
    /* Audit records are written only by explicit audit_record calls. */
    (void)state_ptr;
}

void audit_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int audit_record(AuditState* al, const char* source, const char* action, const char* result) {
    if (!al || !source || !action || !result ||
        source[0] == '\0' || action[0] == '\0' ||
        strlen(source) >= sizeof(al->records[0].source) ||
        strlen(action) >= sizeof(al->records[0].action) ||
        strlen(result) >= sizeof(al->records[0].result) ||
        al->next_id <= 0 || al->next_id == INT_MAX) return -1;
    if (al->record_count >= AUDIT_MAX_RECORDS) {
        al->dropped++;
        return -1;
    }
    AuditRecord* r = &al->records[al->record_count++];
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

const AuditRecord* audit_latest(AuditState* al) {
    if (!al || al->record_count == 0) return NULL;
    return &al->records[al->record_count - 1];
}

int audit_count(AuditState* al) {
    return al ? al->record_count : 0;
}

AuditState* audit_module_state(void) {
    return &state;
}

Module* audit_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "audit", &state, audit_init, audit_run, audit_cleanup);
    }
    return &m;
}
