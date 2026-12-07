#include "diagnostics.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    DiagnosticsState state;
    DiagnosticRecord record;

    diagnostics_init(&state);
    assert(diagnostics_count(&state) == 0);
    assert(diagnostics_record(NULL, DIAGNOSTICS_INFO, 1, "ignored") == -1);
    assert(diagnostics_record(&state, DIAGNOSTICS_INFO, 1, NULL) == -1);
    assert(diagnostics_record(&state, DIAGNOSTICS_INFO, 1, "") == -1);
    assert(diagnostics_record(&state, (DiagnosticsSeverity)99, 1, "bad") == -1);

    assert(diagnostics_record(&state, DIAGNOSTICS_INFO, 7, "started") == 0);
    assert(diagnostics_record(&state, DIAGNOSTICS_ERROR, 42, "failure") == 0);
    assert(diagnostics_count(&state) == 2);
    assert(diagnostics_dropped(&state) == 0);

    assert(diagnostics_get(&state, 0, &record) == 0);
    assert(record.sequence == 1);
    assert(record.severity == DIAGNOSTICS_INFO);
    assert(record.code == 7);
    assert(strcmp(record.message, "started") == 0);
    assert(diagnostics_get(&state, 1, &record) == 0);
    assert(record.sequence == 2);
    assert(record.severity == DIAGNOSTICS_ERROR);
    assert(strcmp(record.message, "failure") == 0);
    assert(diagnostics_get(&state, 2, &record) == -1);
    assert(diagnostics_get(&state, 0, NULL) == -1);

    for (size_t i = 0; i < DIAGNOSTICS_CAPACITY; ++i) {
        char message[32];
        (void)snprintf(message, sizeof(message), "event-%zu", i);
        assert(diagnostics_record(&state, DIAGNOSTICS_DEBUG, (int)i, message) == 0);
    }
    assert(diagnostics_count(&state) == DIAGNOSTICS_CAPACITY);
    assert(diagnostics_dropped(&state) == 2);
    assert(diagnostics_get(&state, 0, &record) == 0);
    assert(record.sequence == 3);
    assert(strcmp(record.message, "event-0") == 0);
    assert(diagnostics_get(&state, DIAGNOSTICS_CAPACITY - 1, &record) == 0);
    assert(strcmp(record.message, "event-127") == 0);

    diagnostics_clear(&state);
    assert(diagnostics_count(&state) == 0);
    assert(diagnostics_dropped(&state) == 0);
    assert(diagnostics_record(&state, DIAGNOSTICS_FATAL, -1, "reset") == 0);
    assert(diagnostics_get(&state, 0, &record) == 0);
    assert(record.sequence == 1);

    puts("test_diagnostics: OK");
    return 0;
}
