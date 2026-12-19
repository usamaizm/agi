#ifndef SCAN_H
#define SCAN_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Registers a target exactly: empty or over-long labels
 * (never truncated into a collision) and duplicate labels
 * reject (-1). Registering a target is not a scan, so the
 * scan counters are untouched. Returns the target index. */
int scan_add_target(ScanState* ss, const char* label);
/* Refused (-1, state untouched): no scanner exists, so a
 * registered label is never reported found, stamped, or
 * counted as a successful scan by fiat. Producer-reported
 * outcomes arrive via scan_handle_message. */
int scan_execute(ScanState* ss, const char* target, int confidence);
int scan_get_count(ScanState* ss);
ScanResult* scan_get_result(ScanState* ss, int index);
/* Exact successful/total over producer-reported outcomes,
 * or -1 when no outcome has been reported. */
float scan_success_rate(ScanState* ss);

/* Binary MSG_NOTIFY payload for scan_handle_message: one
 * producer-reported scan outcome, appended exactly;
 * nothing is scanned by message. */
typedef struct {
    char label[MAX_SCAN_LABEL]; /* nonempty, zero-padded */
    int32_t confidence;         /* 0..100, as reported */
    int32_t found;              /* exactly 0/1 */
    int64_t scan_time;          /* >= 0, 0 = unreported */
} ScanReportMsg;

/* Real handler (dummy-handler tranche 26): MSG_NOTIFY
 * ScanReportMsg appends the producer-reported outcome
 * exactly; a duplicate label and a full table reject, and
 * total/successful/failed/last_scan_time stay exact on
 * append. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int scan_handle_message(const Message* msg);

ScanState* scan_module_state(void);
Module* scan_module(void);

#endif
