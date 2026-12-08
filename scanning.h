#ifndef SCANNING_H
#define SCANNING_H

#include "module.h"
#include "scan.h"
#include <time.h>

#define MAX_SCAN_PATTERNS 16
#define MAX_PATTERN_TEXT 64

typedef struct {
    char pattern[MAX_PATTERN_TEXT];
    int hit_count;
    int last_result;
} ScanPattern;

typedef struct {
    ScanPattern patterns[MAX_SCAN_PATTERNS];
    int pattern_count;
    int continuous_mode;
    int scan_speed;
    int total_hits;
    time_t continuous_start;
} ScanningState;

void scanning_init(void* state);
void scanning_run(void* state);
void scanning_cleanup(void* state);

int scanning_add_pattern(ScanningState* ss, const char* pattern);
int scanning_scan_once(ScanningState* ss);
int scanning_scan_continuous(ScanningState* ss, int duration_secs);
int scanning_hit_count(ScanningState* ss, const char* pattern);
int scanning_total_hits(ScanningState* ss);

ScanningState* scanning_module_state(void);
Module* scanning_module(void);

#endif
