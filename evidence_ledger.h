#ifndef EVIDENCE_LEDGER_H
#define EVIDENCE_LEDGER_H
#include <stddef.h>
#include <stdint.h>
#include "knowledge_graph.h"
#define EVIDENCE_LEDGER_MAX_RECORDS 8192
#define EVIDENCE_LEDGER_TEXT 96
typedef enum { EVIDENCE_SUPPORTS_ASSERTION=1, EVIDENCE_REFUTES_ASSERTION=2, EVIDENCE_CONTEXTUALIZES_ASSERTION=3 } EvidenceRelation;
typedef struct {
 uint64_t evidence_id, assertion_id;
 char source_id[EVIDENCE_LEDGER_TEXT], independence_group[EVIDENCE_LEDGER_TEXT], locator[EVIDENCE_LEDGER_TEXT];
 EvidenceRelation relation; double weight; time_t recorded_at;
} EvidenceRecord;
typedef struct {
 size_t count, supporting_count, refuting_count, contextual_count;
 double support_weight, refute_weight, context_weight;
 int independent_support_groups, independent_refute_groups;
} EvidenceSummary;
void evidence_ledger_init(void);
void evidence_ledger_clear(void);
int64_t evidence_ledger_add(uint64_t assertion_id,const char *source_id,const char *independence_group,const char *locator,EvidenceRelation relation,double weight);
int evidence_ledger_get(uint64_t evidence_id,EvidenceRecord *out);
int evidence_ledger_query(uint64_t assertion_id,EvidenceRecord *out,int max_out);
int evidence_ledger_summarize(uint64_t assertion_id,EvidenceSummary *out);
#endif
