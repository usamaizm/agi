#ifndef SCAN_H
#define SCAN_H

#include "module.h"
#include <time.h>

#define MAX_SCAN_RESULTS 64
#define MAX_SCAN_LABEL 48

typedef struct {
    char label[MAX_SCAN_LABEL];
    int confidence;
    int found;
    time_t scan_time;
} ScanResult;

typedef struct {
    ScanResult results[MAX_SCAN_RESULTS];
    int result_count;
    int total_scans;
    int successful_scans;
    int failed_scans;
    int scan_interval;
    time_t last_scan_time;
} ScanState;

void scan_init(void* state);
void scan_run(void* state);
void scan_cleanup(void* state);

int scan_add_target(ScanState* ss, const char* label);
int scan_execute(ScanState* ss, const char* target, int confidence);
int scan_get_count(ScanState* ss);
ScanResult* scan_get_result(ScanState* ss, int index);
float scan_success_rate(ScanState* ss);

ScanState* scan_module_state(void);
Module* scan_module(void);

#endif
