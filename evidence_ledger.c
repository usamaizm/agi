#include "evidence_ledger.h"

#include <math.h>
#include <string.h>

static EvidenceRecord records[EVIDENCE_LEDGER_MAX_RECORDS];
static size_t record_count;
static uint64_t next_id = 1;

static int text_valid(const char *s) {
    return s && s[0] != '\0' && memchr(s, '\0', EVIDENCE_LEDGER_TEXT) != NULL;
}

void evidence_ledger_init(void) {
    evidence_ledger_clear();
}

void evidence_ledger_clear(void) {
    memset(records, 0, sizeof(records));
    record_count = 0;
    next_id = 1;
}

int64_t evidence_ledger_add(uint64_t assertion_id, const char *source_id,
                            const char *group, const char *locator,
                            EvidenceRelation relation, double weight) {
    Assertion assertion;
    if (!assertion_id || kg_assert_get(assertion_id, &assertion) != 0 ||
        assertion.status == ASSERT_RETRACTED || !text_valid(source_id) ||
        !text_valid(group) ||
        (locator && memchr(locator, '\0', EVIDENCE_LEDGER_TEXT) == NULL) ||
        (relation != EVIDENCE_SUPPORTS_ASSERTION &&
         relation != EVIDENCE_REFUTES_ASSERTION &&
         relation != EVIDENCE_CONTEXTUALIZES_ASSERTION) ||
        !isfinite(weight) || weight <= 0.0 || weight > 1.0 ||
        record_count >= EVIDENCE_LEDGER_MAX_RECORDS ||
        next_id == 0 || next_id > INT64_MAX) {
        return -1;
    }

    /* A source group represents one independent origin. Syndicated copies
     * or alternate URLs from the same origin must not inflate corroboration. */
    for (size_t i = 0; i < record_count; ++i) {
        if (records[i].assertion_id == assertion_id &&
            strcmp(records[i].independence_group, group) == 0) {
            return -1;
        }
    }

    EvidenceRecord *record = &records[record_count];
    memset(record, 0, sizeof(*record));
    record->evidence_id = next_id++;
    record->assertion_id = assertion_id;
    memcpy(record->source_id, source_id, strlen(source_id) + 1);
    memcpy(record->independence_group, group, strlen(group) + 1);
    if (locator) memcpy(record->locator, locator, strlen(locator) + 1);
    record->relation = relation;
    record->weight = weight;
    record->recorded_at = time(NULL);
    ++record_count;
    return (int64_t)record->evidence_id;
}

int evidence_ledger_get(uint64_t evidence_id, EvidenceRecord *out) {
    if (!evidence_id || !out) return -1;
    for (size_t i = 0; i < record_count; ++i) {
        if (records[i].evidence_id == evidence_id) {
            *out = records[i];
            return 0;
        }
    }
    return -1;
}

int evidence_ledger_query(uint64_t assertion_id, EvidenceRecord *out,
                          int max_out) {
    if (!assertion_id || !out || max_out <= 0) return -1;
    int count = 0;
    for (size_t i = 0; i < record_count && count < max_out; ++i) {
        if (records[i].assertion_id == assertion_id) out[count++] = records[i];
    }
    return count;
}

int evidence_ledger_summarize(uint64_t assertion_id, EvidenceSummary *out) {
    Assertion assertion;
    if (!assertion_id || !out ||
        kg_assert_get(assertion_id, &assertion) != 0) return -1;

    EvidenceSummary summary;
    memset(&summary, 0, sizeof(summary));
    for (size_t i = 0; i < record_count; ++i) {
        const EvidenceRecord *record = &records[i];
        if (record->assertion_id != assertion_id) continue;
        ++summary.count;
        if (record->relation == EVIDENCE_SUPPORTS_ASSERTION) {
            ++summary.supporting_count;
            summary.support_weight += record->weight;
            ++summary.independent_support_groups;
        } else if (record->relation == EVIDENCE_REFUTES_ASSERTION) {
            ++summary.refuting_count;
            summary.refute_weight += record->weight;
            ++summary.independent_refute_groups;
        } else {
            ++summary.contextual_count;
            summary.context_weight += record->weight;
        }
    }

    if (!isfinite(summary.support_weight) || !isfinite(summary.refute_weight) ||
        !isfinite(summary.context_weight)) return -1;
    *out = summary;
    return 0;
}
