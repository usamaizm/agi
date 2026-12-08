#include "scanning.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

void scanning_init(void* state) {
    ScanningState* ss = (ScanningState*)state;
    ss->pattern_count = 0;
    ss->continuous_mode = 0;
    ss->scan_speed = 1;
    ss->total_hits = 0;
    ss->continuous_start = 0;
    for (int i = 0; i < MAX_SCAN_PATTERNS; i++) {
        ss->patterns[i].pattern[0] = '\0';
        ss->patterns[i].hit_count = 0;
        ss->patterns[i].last_result = 0;
    }
}

void scanning_run(void* state) {
    ScanningState* ss = (ScanningState*)state;

    if (ss->continuous_mode) {
        time_t elapsed = time(NULL) - ss->continuous_start;
        if (elapsed > 0) {
            printf("[scanning] continuous scan: %ds elapsed, %d hits (%.1f/s)\n",
                   (int)elapsed, ss->total_hits,
                   (float)ss->total_hits / elapsed);
        }
    }

    printf("[scanning] %d patterns, %d total hits%s\n",
           ss->pattern_count, ss->total_hits,
           ss->continuous_mode ? " [CONTINUOUS]" : "");
}

void scanning_cleanup(void* state) {
    ScanningState* ss = (ScanningState*)state;
    ss->continuous_mode = 0;
}

int scanning_add_pattern(ScanningState* ss, const char* pattern) {
    if (!ss || !pattern || ss->pattern_count >= MAX_SCAN_PATTERNS) return -1;

    ScanPattern* p = &ss->patterns[ss->pattern_count++];
    strncpy(p->pattern, pattern, MAX_PATTERN_TEXT - 1);
    p->pattern[MAX_PATTERN_TEXT - 1] = '\0';
    p->hit_count = 0;
    p->last_result = 0;
    return ss->pattern_count - 1;
}

int scanning_scan_once(ScanningState* ss) {
    if (!ss) return -1;

    int hits = 0;
    for (int i = 0; i < ss->pattern_count; i++) {
        ScanPattern* p = &ss->patterns[i];
        p->last_result = rand() % 2;
        if (p->last_result) {
            p->hit_count++;
            hits++;
        }
    }

    ss->total_hits += hits;
    return hits;
}

int scanning_scan_continuous(ScanningState* ss, int duration_secs) {
    if (!ss) return -1;

    ss->continuous_mode = 1;
    ss->continuous_start = time(NULL);
    time_t end_time = ss->continuous_start + duration_secs;

    int total = 0;
    while (time(NULL) < end_time) {
        total += scanning_scan_once(ss);
    }

    ss->continuous_mode = 0;
    return total;
}

int scanning_hit_count(ScanningState* ss, const char* pattern) {
    if (!ss || !pattern) return -1;
    for (int i = 0; i < ss->pattern_count; i++) {
        if (strcmp(ss->patterns[i].pattern, pattern) == 0) {
            return ss->patterns[i].hit_count;
        }
    }
    return -1;
}

int scanning_total_hits(ScanningState* ss) {
    return ss ? ss->total_hits : 0;
}

static ScanningState state = {0};

ScanningState* scanning_module_state(void) {
    return &state;
}

Module* scanning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "scanning", &state, scanning_init, scanning_run, scanning_cleanup);
    }
    return &m;
}
