#include "diagnostics.h"

#include <string.h>

void diagnostics_init(DiagnosticsState* state) {
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->next_sequence = 1;
}

int diagnostics_record(DiagnosticsState* state,
                       DiagnosticsSeverity severity,
                       int code,
                       const char* message) {
    if (!state || !message || !message[0] ||
        severity < DIAGNOSTICS_DEBUG || severity > DIAGNOSTICS_FATAL) {
        return -1;
    }

    DiagnosticRecord* record = &state->records[state->next];
    record->sequence = state->next_sequence++;
    record->timestamp = time(NULL);
    record->severity = severity;
    record->code = code;

    size_t length = strlen(message);
    if (length >= sizeof(record->message)) {
        length = sizeof(record->message) - 1;
    }
    memcpy(record->message, message, length);
    record->message[length] = '\0';

    state->next = (state->next + 1) % DIAGNOSTICS_CAPACITY;
    if (state->count < DIAGNOSTICS_CAPACITY) {
        state->count++;
    } else {
        state->dropped_count++;
    }
    return 0;
}

int diagnostics_get(const DiagnosticsState* state,
                    size_t index,
                    DiagnosticRecord* out) {
    if (!state || !out || index >= state->count) return -1;

    size_t oldest = (state->next + DIAGNOSTICS_CAPACITY - state->count)
                    % DIAGNOSTICS_CAPACITY;
    size_t slot = (oldest + index) % DIAGNOSTICS_CAPACITY;
    *out = state->records[slot];
    return 0;
}

size_t diagnostics_count(const DiagnosticsState* state) {
    return state ? state->count : 0;
}

uint64_t diagnostics_dropped(const DiagnosticsState* state) {
    return state ? state->dropped_count : 0;
}

void diagnostics_clear(DiagnosticsState* state) {
    if (!state) return;
    memset(state->records, 0, sizeof(state->records));
    state->next = 0;
    state->count = 0;
    state->next_sequence = 1;
    state->dropped_count = 0;
}
