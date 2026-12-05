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
    printf("[Complaints] Module initialized\n");
}

void complaints_run(void* state_ptr) {
    ComplaintsState* cs = (ComplaintsState*)state_ptr;
    if (!cs) return;
    
    // In a real implementation, we might process complaints here
    // For now, we just maintain the state
}

void complaints_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int complaints_add(ComplaintsState* cs, const char* text, int severity) {
    if (!cs || !text || cs->complaint_count >= MAX_COMPLAINTS) return -1;
    
    // Validate severity
    if (severity < 1) severity = 1;
    if (severity > 5) severity = 5;
    
    Complaint* c = &cs->complaints[cs->complaint_count++];
    strncpy(c->text, text, sizeof(c->text) - 1);
    c->text[sizeof(c->text) - 1] = '\0';
    c->severity = severity;
    c->timestamp = time(NULL);
    c->resolved = 0;
    
    cs->unresolved_count++;
    return cs->complaint_count - 1; // Return index of added complaint
}

int complaints_resolve(ComplaintsState* cs, int index) {
    if (!cs || index < 0 || index >= cs->complaint_count) return -1;
    
    Complaint* c = &cs->complaints[index];
    if (c->resolved) return -1; // Already resolved
    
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