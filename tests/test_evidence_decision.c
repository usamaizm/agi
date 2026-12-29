#include "hypothesis_engine.h"
#include "decision_engine.h"
#include "approval_manager.h"
#include "artifact_integrity.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 HypothesisEngine he;hypothesis_engine_init(&he);uint32_t h=hypothesis_add(&he,"Cache reduces latency");
 assert(h&&hypothesis_add_evidence(&he,h,EVIDENCE_SUPPORTS,0.7,"benchmark-A"));
 assert(hypothesis_get(&he,h)->status==HYPOTHESIS_SUPPORTED);
 assert(hypothesis_add_evidence(&he,h,EVIDENCE_REFUTES,0.4,"benchmark-B"));
 assert(hypothesis_get(&he,h)->status==HYPOTHESIS_MIXED);
 assert(!hypothesis_add_evidence(&he,h,EVIDENCE_SUPPORTS,0.2,"benchmark-A"));
 DecisionProblem dp;decision_problem_init(&dp);int c1=decision_add_criterion(&dp,"quality",2.0);int c2=decision_add_criterion(&dp,"cost",1.0);
 uint32_t a=decision_add_candidate(&dp,"Option A"),b=decision_add_candidate(&dp,"Option B");
 assert(c1==0&&c2==1&&a&&b);
 assert(decision_set_value(&dp,a,0,0.9)&&decision_set_value(&dp,a,1,0.4));
 assert(decision_set_value(&dp,b,0,0.7)&&decision_set_value(&dp,b,1,0.9));
 DecisionResult best;assert(decision_recommend(&dp,&best)&&best.candidate_id==b);
 DecisionResult ranked[2];size_t count=0;assert(decision_score(&dp,ranked,2,&count)&&count==2&&ranked[0].candidate_id==b);
 ApprovalManager am;approval_manager_init(&am);uint32_t q=approval_request(&am,"agent-A","deploy","service-X",2,500);
 assert(q&&!approval_cast(&am,q,"agent-A",true,100));
 assert(approval_cast(&am,q,"reviewer-1",true,100));
 assert(approval_get(&am,q,100)->status==APPROVAL_PENDING);
 assert(approval_cast(&am,q,"reviewer-2",true,100));
 assert(approval_get(&am,q,100)->status==APPROVAL_GRANTED);
 uint32_t q2=approval_request(&am,"agent-A","delete","record-Y",1,200);
 assert(q2&&!approval_cast(&am,q2,"reviewer-3",true,200));
 assert(approval_get(&am,q2,200)->status==APPROVAL_EXPIRED);
 ArtifactIntegrity ai;artifact_integrity_init(&ai);uint32_t id=artifact_integrity_register(&ai,"model.bin","sha256:abc");
 assert(id&&artifact_integrity_verify(&ai,id,"sha256:abc"));
 assert(!artifact_integrity_verify(&ai,id,"sha256:bad")&&ai.mismatches==1);
 assert(artifact_integrity_update(&ai,id,"sha256:def"));
 assert(artifact_integrity_get(&ai,id)->version==2&&artifact_integrity_verify(&ai,id,"sha256:def"));
 /* Malformed caller-owned engine state must fail closed, not index past arrays. */
 HypothesisEngine corrupt; hypothesis_engine_init(&corrupt);
 corrupt.count=HYPOTHESIS_MAX+1;
 assert(hypothesis_add(&corrupt,"unsafe")==0);
 assert(hypothesis_get(&corrupt,1)==NULL);
 hypothesis_engine_init(&corrupt);
 uint32_t ch=hypothesis_add(&corrupt,"bounded hypothesis");
 assert(ch);
 corrupt.items[0].evidence_count=HYPOTHESIS_EVIDENCE_MAX+1;
 assert(!hypothesis_add_evidence(&corrupt,ch,EVIDENCE_SUPPORTS,0.5,"source-X"));
 assert(hypothesis_get(&corrupt,ch)==NULL);
 puts("evidence and governance tests passed");return 0;
}
