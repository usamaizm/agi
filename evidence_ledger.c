#include "evidence_ledger.h"
#include <math.h>
#include <string.h>
static EvidenceRecord records[EVIDENCE_LEDGER_MAX_RECORDS];
static size_t record_count;
static uint64_t next_id=1;
static int text_valid(const char *s){return s && s[0] && memchr(s,'\\0',EVIDENCE_LEDGER_TEXT)!=NULL;}
void evidence_ledger_init(void){evidence_ledger_clear();}
void evidence_ledger_clear(void){memset(records,0,sizeof(records));record_count=0;next_id=1;}
int64_t evidence_ledger_add(uint64_t aid,const char *source,const char *group,const char *locator,EvidenceRelation relation,double weight){
 Assertion a;
 if(!aid||kg_assert_get(aid,&a)!=0||a.status==ASSERT_RETRACTED||!text_valid(source)||!text_valid(group)||(locator&&memchr(locator,'\\0',EVIDENCE_LEDGER_TEXT)==NULL)||(relation!=EVIDENCE_SUPPORTS_ASSERTION&&relation!=EVIDENCE_REFUTES_ASSERTION&&relation!=EVIDENCE_CONTEXTUALIZES_ASSERTION)||!isfinite(weight)||weight<=0.0||weight>1.0||record_count>=EVIDENCE_LEDGER_MAX_RECORDS||next_id==0||next_id>INT64_MAX)return -1;
 for(size_t i=0;i<record_count;i++)if(records[i].assertion_id==aid&&strcmp(records[i].independence_group,group)==0)return -1;
 EvidenceRecord *r=&records[record_count];memset(r,0,sizeof(*r));r->evidence_id=next_id++;r->assertion_id=aid;
 memcpy(r->source_id,source,strlen(source)+1);memcpy(r->independence_group,group,strlen(group)+1);if(locator)memcpy(r->locator,locator,strlen(locator)+1);
 r->relation=relation;r->weight=weight;r->recorded_at=time(NULL);record_count++;return (int64_t)r->evidence_id;
}
int evidence_ledger_get(uint64_t id,EvidenceRecord *out){if(!id||!out)return -1;for(size_t i=0;i<record_count;i++)if(records[i].evidence_id==id){*out=records[i];return 0;}return -1;}
int evidence_ledger_query(uint64_t aid,EvidenceRecord *out,int max){if(!aid||!out||max<=0)return -1;int n=0;for(size_t i=0;i<record_count&&n<max;i++)if(records[i].assertion_id==aid)out[n++]=records[i];return n;}
int evidence_ledger_summarize(uint64_t aid,EvidenceSummary *out){
 Assertion a;if(!aid||!out||kg_assert_get(aid,&a)!=0)return -1;EvidenceSummary s;memset(&s,0,sizeof(s));
 for(size_t i=0;i<record_count;i++){EvidenceRecord *r=&records[i];if(r->assertion_id!=aid)continue;s.count++;
 if(r->relation==EVIDENCE_SUPPORTS_ASSERTION){s.supporting_count++;s.support_weight+=r->weight;s.independent_support_groups++;}
 else if(r->relation==EVIDENCE_REFUTES_ASSERTION){s.refuting_count++;s.refute_weight+=r->weight;s.independent_refute_groups++;}
 else{s.contextual_count++;s.context_weight+=r->weight;}}
 if(!isfinite(s.support_weight)||!isfinite(s.refute_weight)||!isfinite(s.context_weight))return -1;*out=s;return 0;
}
