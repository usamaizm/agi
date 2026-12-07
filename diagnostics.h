#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

/*
 * diagnostics.h — bounded, caller-supplied diagnostic event history.
 *
 * Records are created only by explicit diagnostics_record() calls.
 * The module does not infer health, invent events, or emit rewards.
 */

#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* Fixed capacity keeps memory use deterministic and bounded. */
#define DIAGNOSTICS_CAPACITY 128
#define DIAGNOSTICS_MESSAGE_MAX 192

typedef enum {
    DIAGNOSTICS_DEBUG = 0,
    DIAGNOSTICS_INFO,
    DIAGNOSTICS_WARNING,
    DIAGNOSTICS_ERROR,
    DIAGNOSTICS_FATAL
} DiagnosticsSeverity;

typedef struct {
    uint64_t sequence;
    time_t timestamp;
    DiagnosticsSeverity severity;
    int code;
    char message[DIAGNOSTICS_MESSAGE_MAX];
} DiagnosticRecord;

typedef struct {
    DiagnosticRecord records[DIAGNOSTICS_CAPACITY];
    size_t next;
    size_t count;
    uint64_t next_sequence;
    uint64_t dropped_count;
} DiagnosticsState;

/* Initialize or reset a diagnostics history. NULL is safely ignored. */
void diagnostics_init(DiagnosticsState* state);

/*
 * Append a diagnostic record.
 * Returns 0 on success and -1 for invalid arguments.
 * When full, the oldest record is overwritten and dropped_count increases.
 */
int diagnostics_record(DiagnosticsState* state,
                       DiagnosticsSeverity severity,
                       int code,
                       const char* message);

/*
 * Read a record by chronological, zero-based index (oldest first).
 * Returns 0 on success and -1 for invalid arguments or out-of-range index.
 */
int diagnostics_get(const DiagnosticsState* state,
                    size_t index,
                    DiagnosticRecord* out);

/* Number of currently retained records, or 0 for NULL. */
size_t diagnostics_count(const DiagnosticsState* state);

/* Number of overwritten records, or 0 for NULL. */
uint64_t diagnostics_dropped(const DiagnosticsState* state);

/* Clear retained records and reset the dropped counter. */
void diagnostics_clear(DiagnosticsState* state);

#endif
