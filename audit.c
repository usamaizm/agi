/*
 * audit.c — bounded in-memory records of explicitly reported actions.
 * Records are created only through audit_record() or the message
 * handler; the module callback does not invent events or infer
 * successful outcomes. Fields record exactly: empty or over-long
 * text rejects instead of truncating into a different record.
 */
#include "audit.h"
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
    /* Audit records are created only by explicit audit_record() calls. */
    (void)state_ptr;
}

void audit_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static int audit_fields_valid(const char* source, const char* action,
                              const char* result) {
    return source && source[0] && strlen(source) < 32 &&
           action && action[0] && strlen(action) < AUDIT_TEXT_MAX &&
           result && result[0] && strlen(result) < AUDIT_TEXT_MAX;
}

static int audit_append(AuditState* al, const char* source,
                        const char* action, const char* result,
                        time_t timestamp) {
    AuditRecord* r = &al->records[al->record_count++];
    memset(r, 0, sizeof(AuditRecord));
    r->id = al->next_id++;
    memcpy(r->source, source, strlen(source));
    memcpy(r->action, action, strlen(action));
    memcpy(r->result, result, strlen(result));
    r->timestamp = timestamp;
    return r->id;
}

int audit_record(AuditState* al, const char* source, const char* action, const char* result) {
    if (!al || !audit_fields_valid(source, action, result)) return -1;
    if (al->record_count >= AUDIT_MAX_RECORDS) {
        al->dropped++;
        return -1;
    }
    return audit_append(al, source, action, result, time(NULL));
}

const AuditRecord* audit_latest(AuditState* al) {
    if (!al || al->record_count == 0) return NULL;
    return &al->records[al->record_count - 1];
}

int audit_count(AuditState* al) {
    return al ? al->record_count : 0;
}

static int audit_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int audit_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY || msg->size != sizeof(AuditMsg)) {
        return -1;
    }
    AuditMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.timestamp < 0 ||
        state.record_count >= AUDIT_MAX_RECORDS ||
        !audit_padded_field(payload.source, sizeof(payload.source)) ||
        !audit_padded_field(payload.action, sizeof(payload.action)) ||
        !audit_padded_field(payload.result, sizeof(payload.result))) {
        return -1;
    }
    (void)audit_append(&state, payload.source, payload.action,
                       payload.result, (time_t)payload.timestamp);
    return 0;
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
