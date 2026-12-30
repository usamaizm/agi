#include "scan.h"
#include "memory_safety.h"
#include <string.h>

static ScanState scan_state = {0};

static int scan_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int scan_count_valid(const ScanState* ss) {
    return ss->result_count >= 0 &&
           ss->result_count <= MAX_SCAN_RESULTS;
}

void scan_init(void* state) {
    /* scan_interval records as unreported (0); no interval
     * is invented. */
    if (state) memset(state, 0, sizeof(ScanState));
}

void scan_run(void* state) {
    /* Ticking scans nothing. */
    (void)state;
}

void scan_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(ScanState));
}

int scan_add_target(ScanState* ss, const char* label) {
    if (!ss || !label || label[0] == '\0' ||
        strlen(label) >= MAX_SCAN_LABEL ||
        !scan_count_valid(ss) ||
        ss->result_count >= MAX_SCAN_RESULTS) {
        return -1;
    }
    for (int i = 0; i < ss->result_count; i++) {
        if (strcmp(ss->results[i].label, label) == 0) return -1;
    }
    ScanResult* r = &ss->results[ss->result_count];
    memset(r, 0, sizeof(*r));
    safe_strcpy(r->label, label, sizeof(r->label));
    return ss->result_count++;
}

int scan_execute(ScanState* ss, const char* target, int confidence) {
    /* No scanner exists: refuse rather than fabricate a
     * found result, a timestamp, and a success count. */
    (void)ss;
    (void)target;
    (void)confidence;
    return -1;
}

int scan_get_count(ScanState* ss) {
    return ss ? ss->result_count : 0;
}

ScanResult* scan_get_result(ScanState* ss, int index) {
    if (!ss || index < 0 || index >= ss->result_count ||
        !scan_count_valid(ss)) {
        return NULL;
    }
    return &ss->results[index];
}

float scan_success_rate(ScanState* ss) {
    if (!ss || ss->total_scans <= 0) return -1.0f;
    return (float)ss->successful_scans / (float)ss->total_scans;
}

int scan_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ScanReportMsg)) {
        return -1;
    }
    ScanReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!scan_padded_field(payload.label, sizeof(payload.label)) ||
        payload.confidence < 0 || payload.confidence > 100 ||
        (payload.found != 0 && payload.found != 1) ||
        payload.scan_time < 0 ||
        !scan_count_valid(&scan_state) ||
        scan_state.result_count >= MAX_SCAN_RESULTS ||
        scan_state.total_scans < 0 ||
        scan_state.successful_scans < 0 ||
        scan_state.failed_scans < 0) {
        return -1;
    }
    for (int i = 0; i < scan_state.result_count; i++) {
        if (strcmp(scan_state.results[i].label, payload.label) == 0) {
            return -1;
        }
    }
    ScanResult* r = &scan_state.results[scan_state.result_count];
    memset(r, 0, sizeof(*r));
    safe_strcpy(r->label, payload.label, sizeof(r->label));
    r->confidence = payload.confidence;
    r->found = payload.found;
    r->scan_time = (time_t)payload.scan_time;
    scan_state.result_count++;
    scan_state.total_scans++;
    if (payload.found) {
        scan_state.successful_scans++;
    } else {
        scan_state.failed_scans++;
    }
    if (r->scan_time > scan_state.last_scan_time) {
        scan_state.last_scan_time = r->scan_time;
    }
    return 0;
}

ScanState* scan_module_state(void) {
    return &scan_state;
}

Module* scan_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "scan", &scan_state, scan_init, scan_run, scan_cleanup);
    }
    return &m;
}
