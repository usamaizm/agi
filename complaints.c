/*
 * complaints.c — bounded complaints, exact. Severity is
 * producer evidence: out-of-range severity rejects instead of
 * clamping, over-long text rejects instead of truncating, and
 * unresolved_count is exact on append/resolve.
 */
#include "complaints.h"
#include "module.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static ComplaintsState state = {0};

void complaints_init(void* state_ptr) {
    ComplaintsState* cs = (ComplaintsState*)state_ptr;
    if (!cs) return;
    memset(cs, 0, sizeof(ComplaintsState));
}

void complaints_run(void* state_ptr) {
    /* Complaints change only by explicit add/resolve calls. */
    (void)state_ptr;
}

void complaints_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static int complaints_append(ComplaintsState* cs, const char* text,
                             int severity, time_t timestamp) {
    if (!cs || !text || !text[0] ||
        strlen(text) >= MAX_COMPLAINT_LENGTH ||
        severity < 1 || severity > 5 ||
        cs->complaint_count >= MAX_COMPLAINTS) {
        return -1;
    }
    Complaint* c = &cs->complaints[cs->complaint_count];
    memset(c, 0, sizeof(Complaint));
    memcpy(c->text, text, strlen(text));
    c->severity = severity;
    c->timestamp = timestamp;
    c->resolved = 0;
    cs->complaint_count++;
    cs->unresolved_count++;
    return cs->complaint_count - 1;
}

int complaints_add(ComplaintsState* cs, const char* text, int severity) {
    return complaints_append(cs, text, severity, time(NULL));
}

int complaints_resolve(ComplaintsState* cs, int index) {
    if (!cs || index < 0 || index >= cs->complaint_count) return -1;
    Complaint* c = &cs->complaints[index];
    if (c->resolved) return -1; /* Already resolved */
    c->resolved = 1;
    cs->unresolved_count--;
    return 0;
}

const Complaint* complaints_get_latest(ComplaintsState* cs) {
    if (!cs || cs->complaint_count == 0) return NULL;
    return &cs->complaints[cs->complaint_count - 1];
}

void complaints_list_unresolved(ComplaintsState* cs) {
    if (!cs) return;
    printf("[Complaints] Unresolved complaints (%d):\n", cs->unresolved_count);
    for (int i = 0; i < cs->complaint_count; i++) {
        Complaint* c = &cs->complaints[i];
        if (!c->resolved) {
            printf("  [%d] %s (severity: %d)\n", i, c->text, c->severity);
        }
    }
}

static int complaints_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int complaints_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ComplaintMsg)) {
        return -1;
    }
    ComplaintMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.severity < 1 || payload.severity > 5 ||
        payload.timestamp < 0 ||
        !complaints_padded_field(payload.text, sizeof(payload.text))) {
        return -1;
    }
    return complaints_append(&state, payload.text, payload.severity,
                             (time_t)payload.timestamp) >= 0 ? 0 : -1;
}

ComplaintsState* complaints_module_state(void) {
    return &state;
}

Module* complaints_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "complaints", &state, complaints_init, complaints_run, complaints_cleanup);
    }
    return &m;
}
