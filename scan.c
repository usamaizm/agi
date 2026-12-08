#include "scan.h"
#include <string.h>
#include <inttypes.h>
#include <stdio.h>
#include <time.h>

void scan_init(void* state) {
    ScanState* ss = (ScanState*)state;
    ss->result_count = 0;
    ss->total_scans = 0;
    ss->successful_scans = 0;
    ss->failed_scans = 0;
    ss->scan_interval = 60;
    ss->last_scan_time = 0;
    for (int i = 0; i < MAX_SCAN_RESULTS; i++) {
        ss->results[i].found = 0;
    }
}

void scan_run(void* state) {
    ScanState* ss = (ScanState*)state;
    time_t now = time(NULL);
    int rate = ss->total_scans > 0
        ? (ss->successful_scans * 100) / ss->total_scans : 0;
    printf("[scan] %d scans (%d%% success), %d targets, last=%" PRIdMAX "\n",
           ss->total_scans, rate, ss->result_count,
           now - ss->last_scan_time);
}

void scan_cleanup(void* state) {
    (void)state;
}

int scan_add_target(ScanState* ss, const char* label) {
    if (!ss || !label || ss->result_count >= MAX_SCAN_RESULTS) return -1;

    ScanResult* r = &ss->results[ss->result_count++];
    strncpy(r->label, label, MAX_SCAN_LABEL - 1);
    r->label[MAX_SCAN_LABEL - 1] = '\0';
    r->confidence = 0;
    r->found = 0;
    r->scan_time = 0;
    return ss->result_count - 1;
}

int scan_execute(ScanState* ss, const char* target, int confidence) {
    if (!ss || !target) return -1;

    ss->total_scans++;
    ss->last_scan_time = time(NULL);

    for (int i = 0; i < ss->result_count; i++) {
        if (strcmp(ss->results[i].label, target) == 0) {
            ss->results[i].found = 1;
            ss->results[i].confidence = confidence;
            ss->results[i].scan_time = ss->last_scan_time;
            ss->successful_scans++;
            return i;
        }
    }

    ss->failed_scans++;
    return -1;
}

int scan_get_count(ScanState* ss) {
    return ss ? ss->result_count : 0;
}

ScanResult* scan_get_result(ScanState* ss, int index) {
    if (!ss || index < 0 || index >= ss->result_count) return NULL;
    return &ss->results[index];
}

float scan_success_rate(ScanState* ss) {
    if (!ss || ss->total_scans == 0) return 0.0f;
    return (float)ss->successful_scans / (float)ss->total_scans;
}

static ScanState scan_state = {0};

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
