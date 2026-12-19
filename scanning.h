#ifndef SCANNING_H
#define SCANNING_H

#include "module.h"
#include "port.h"
#include "scan.h"
#include <stdint.h>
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

/* Registers exactly: empty or over-long patterns (never
 * truncated into a collision) and duplicates reject (-1).
 * Returns the pattern index. */
int scanning_add_pattern(ScanningState* ss, const char* pattern);
/* Refused (-1, state untouched): no scanner exists, so
 * hits are never fabricated. Producer-reported pattern
 * outcomes arrive via scanning_handle_message. */
int scanning_scan_once(ScanningState* ss);
/* Refused (-1, state untouched) for the same reason; no
 * continuous mode is entered and nothing busy-loops. */
int scanning_scan_continuous(ScanningState* ss, int duration_secs);
int scanning_hit_count(ScanningState* ss, const char* pattern);
int scanning_total_hits(ScanningState* ss);

/* Binary MSG_NOTIFY payload for scanning_handle_message:
 * one producer-reported pattern outcome, appended exactly;
 * nothing is scanned by message. */
typedef struct {
    char pattern[MAX_PATTERN_TEXT]; /* nonempty, zero-padded */
    int32_t hit_count;              /* >= 0, as reported */
    int32_t last_result;            /* exactly 0/1 */
} ScanningReportMsg;

/* Real handler (dummy-handler tranche 26): MSG_NOTIFY
 * ScanningReportMsg appends the producer-reported pattern
 * exactly; a duplicate pattern and a full table reject,
 * and total_hits stays the exact sum on append. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int scanning_handle_message(const Message* msg);

ScanningState* scanning_module_state(void);
Module* scanning_module(void);

#endif
