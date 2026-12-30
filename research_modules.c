#include "research_modules.h"
#include <math.h>
#include <string.h>

static bool copy_text(char *dst, size_t cap, const char *src) {
    if (!dst || !cap || !src || !src[0] || strlen(src) >= cap) return false;
    memcpy(dst, src, strlen(src) + 1);
    return true;
}
void provenance_init(ProvenanceState*s){if(s){memset(s,0,sizeof(*s));
    s->next_id=1;}}
uint32_t provenance_add(ProvenanceState*s,RmSourceKind k,float c,const char*src,const char*ev){
 if(!s||s->count==RM_CAPACITY||k<RM_SOURCE_OBSERVATION||k>RM_SOURCE_EXTERNAL||!isfinite(c)||c<0
     ||c>1)return 0;
 RmProvenance x={0};
 if(!copy_text(x.source,sizeof x.source,src)||!copy_text(x.evidence,
     sizeof x.evidence,ev))return 0;
 x.id=s->next_id++;
 if(!x.id)x.id=s->next_id++;
 x.kind=k;
 x.confidence=c;
 s->items[s->count++]=x;
     return x.id;
}
const RmProvenance*provenance_get(const ProvenanceState*s,uint32_t id){if(!s||!id)return NULL;
    for(size_t i=0;i<s->count;i++)if(s->items[i].id==id)return &s->items[i];
    return NULL;}
bool provenance_set_verified(ProvenanceState*s,uint32_t id,bool v){if(!s)return false;
    for(size_t i=0;i<s->count;i++)if(s->items[i].id==id){s->items[i].verified=v;
    return true;
    }return false;}
void knowledge_store_init(KnowledgeStoreState*s){if(s)memset(s,0,sizeof(*s));}
int knowledge_store_put(KnowledgeStoreState*s,const char*sub,const char*pred,const char*obj,
    uint32_t pid){
 if(!s||s->count==RM_CAPACITY||!sub||!pred||!obj||!sub[0]||!pred[0]||!obj[0])return -1;
 RmAssertion x={0};
 if(!copy_text(x.subject,sizeof x.subject,sub)||!copy_text(x.predicate,
     sizeof x.predicate,pred)||!copy_text(x.object,sizeof x.object,obj))return -1;
 x.provenance_id=pid;
 x.status=RM_ASSERTION_ACTIVE;
 bool conflict=false;
 for(size_t i=0;i<s->count;i++)if(!strcmp(s->items[i].subject,sub)
     &&!strcmp(s->items[i].predicate,pred)&&strcmp(s->items[i].object,obj)
     &&s->items[i].status!=RM_ASSERTION_RETRACTED){s->items[i].status=RM_ASSERTION_DISPUTED;
     conflict=true;}
 if(conflict)x.status=RM_ASSERTION_DISPUTED;
 s->items[s->count]=x;
 return (int)s->count++;
}
const RmAssertion*knowledge_store_get(const KnowledgeStoreState*s,size_t i){return s
    &&i<s->count?&s->items[i]:NULL;}
int knowledge_store_set_status(KnowledgeStoreState*s,size_t i,RmAssertionStatus st){if(!s
    ||i>=s->count||st<RM_ASSERTION_ACTIVE||st>RM_ASSERTION_RETRACTED)return -1;
    s->items[i].status=st;
    return 0;}
void safety_gate_init(SafetyGateState*s){if(s){memset(s,0,sizeof(*s));
    s->enabled=true;
    s->allow_read=true;}}
bool safety_gate_check(SafetyGateState*s,RmAction a){if(!s||a<RM_ACTION_READ
    ||a>RM_ACTION_EXECUTE)return false;
    if(!s->enabled)return true;
    bool ok = a == RM_ACTION_READ ? s->allow_read
        : a == RM_ACTION_WRITE ? s->allow_write
        : a == RM_ACTION_NETWORK ? s->allow_network
        : a == RM_ACTION_SELF_MODIFY ? s->allow_self_modify
        : s->allow_execute;
    if (!ok) s->denied++;
    return ok;
}
void evaluation_init(EvaluationState*s){if(s)memset(s,0,sizeof(*s));}
int evaluation_record(EvaluationState*s,const char*n,double v,uint64_t id){if(!s
    ||s->count==RM_CAPACITY||!isfinite(v)||!id)return -1;
    RmMetric x={0};
    if(!copy_text(x.name,
    sizeof x.name,n))return -1;
    x.value=v;
    x.sample_id=id;
    s->items[s->count]=x;
    return (int)s->count++;
    }
const RmMetric*evaluation_get(const EvaluationState*s,size_t i){return s
    &&i<s->count?&s->items[i]:NULL;}
void experiment_init(ExperimentState*s){if(s){memset(s,0,sizeof(*s));
    s->next_id=1;}}
uint32_t experiment_begin(ExperimentState*s,const char*h,double p){if(!s||s->count==RM_CAPACITY
    ||!isfinite(p))return 0;
    RmExperiment x={0};
    if(!copy_text(x.hypothesis,sizeof x.hypothesis,
    h))return 0;
    x.id=s->next_id++;
    if(!x.id)x.id=s->next_id++;
    x.predicted=p;
    s->items[s->count++]=x;
    return x.id;}
bool experiment_record_outcome(ExperimentState*s,uint32_t id,double o){if(!s
    ||!isfinite(o))return false;
    for(size_t i=0;i<s->count;i++)if(s->items[i].id==id
    &&!s->items[i].outcome_recorded){s->items[i].observed=o;
    s->items[i].outcome_recorded=true;
    return true;}return false;}
void perception_init(PerceptionState*s){if(s)memset(s,0,sizeof(*s));}
int perception_submit(PerceptionState*s,uint64_t id,uint64_t t,const char*m,const char*src,
    const char*ref,bool valid){if(!s||s->count==RM_CAPACITY||!id)return -1;
    RmObservation x={0};
    if(!copy_text(x.modality,sizeof x.modality,m)||!copy_text(x.source,sizeof x.source,src)
    ||!copy_text(x.data_ref,sizeof x.data_ref,ref))return -1;
    x.id=id;
    x.timestamp=t;
    x.valid=valid;
    s->items[s->count]=x;
    return (int)s->count++;}
const RmObservation*perception_get(const PerceptionState*s,size_t i){return s
    &&i<s->count?&s->items[i]:NULL;}
void planner_init(PlannerState*s){if(s){memset(s,0,sizeof(*s));
    s->next_id=1;}}
uint32_t planner_add(PlannerState*s,const char*d,uint32_t dep){if(!s
    ||s->count==RM_CAPACITY)return 0;
    if(dep){bool found=false;
    for(size_t i=0;i<s->count;i++)if(s->tasks[i].id==dep)found=true;
    if(!found)return 0;
    }RmPlanTask x={0};
    if(!copy_text(x.description,sizeof x.description,d))return 0;
    x.id=s->next_id++;
    if(!x.id)x.id=s->next_id++;
    x.depends_on=dep;
    x.status=dep?RM_TASK_PENDING:RM_TASK_READY;
    s->tasks[s->count++]=x;
    return x.id;}
bool planner_set_status(PlannerState*s,uint32_t id,RmTaskStatus st){if(!s||st<RM_TASK_PENDING
    ||st>RM_TASK_FAILED)return false;
    for(size_t i=0;i<s->count;i++)if(s->tasks[i].id==id){
    if(st==RM_TASK_READY&&s->tasks[i].depends_on){bool done=false;
    for(size_t j=0;j<s->count;j++)if(s->tasks[j].id==s->tasks[i].depends_on
    &&s->tasks[j].status==RM_TASK_DONE)done=true;
    if(!done)return false;}s->tasks[i].status=st;
    return true;}return false;}
const RmPlanTask*planner_next_ready(const PlannerState*s){if(!s)return NULL;
    for(size_t i=0;i<s->count;i++)if(s->tasks[i].status==RM_TASK_READY)return &s->tasks[i];
    return NULL;}
bool uncertainty_set(RmUncertainty*u,double e,double l,double h,bool cal){if(!u||!isfinite(e)
    ||!isfinite(l)||!isfinite(h)||l>e||e>h)return false;
    u->estimate=e;
    u->lower=l;
    u->upper=h;
    u->calibrated=cal;
    return true;}
void reflection_init(ReflectionState*s){if(s)memset(s,0,sizeof(*s));}
bool reflection_record(ReflectionState*s,uint64_t t,const char*sub,const char*f,const char*n){if(!s
    ||s->count==RM_CAPACITY)return false;
    RmReflection x={0};
    if(!copy_text(x.subject,
    sizeof x.subject,sub)||!copy_text(x.finding,sizeof x.finding,f)||!copy_text(x.next_step,
    sizeof x.next_step,n))return false;
    x.timestamp=t;
    s->items[s->count++]=x;
    return true;}
void simulation_init(SimulationState*s){if(s){memset(s,0,sizeof(*s));
    s->next_id=1;}}
uint32_t simulation_begin(SimulationState*s,const char*d,double in){if(!s||s->count==RM_CAPACITY
    ||!isfinite(in))return 0;
    RmSimulation x={0};
    if(!copy_text(x.description,sizeof x.description,
    d))return 0;
    x.id=s->next_id++;
    if(!x.id)x.id=s->next_id++;
    x.input=in;
    s->items[s->count++]=x;
    return x.id;}
bool simulation_complete(SimulationState*s,uint32_t id,double out){if(!s
    ||!isfinite(out))return false;
    for(size_t i=0;i<s->count;i++)if(s->items[i].id==id
    &&!s->items[i].completed){s->items[i].output=out;
    s->items[i].completed=true;
    return true;
    }return false;}
void communication_init(CommunicationState*s){if(s){memset(s,0,sizeof(*s));
    s->next_id=1;}}
uint32_t communication_send(CommunicationState*s,const char*from,const char*to,const char*p){if(!s
    ||s->count==RM_QUEUE_CAPACITY){if(s)s->dropped++;
    return 0;}RmMessage x={0};
    if(!copy_text(x.sender,sizeof x.sender,from)||!copy_text(x.recipient,sizeof x.recipient,to)
    ||!copy_text(x.payload,sizeof x.payload,p))return 0;
    x.id=s->next_id++;
    if(!x.id)x.id=s->next_id++;
    size_t at=(s->head+s->count)%RM_QUEUE_CAPACITY;
    s->items[at]=x;
    s->count++;
    return x.id;}
bool communication_receive(CommunicationState*s,RmMessage*out){if(!s||!out||!s->count)return false;
    *out=s->items[s->head];
    s->head=(s->head+1)%RM_QUEUE_CAPACITY;
    s->count--;
    return true;}
void resource_manager_init(ResourceManagerState*s,uint32_t cap){if(s){memset(s,0,sizeof(*s));
    s->capacity=cap;}}
bool resource_manager_acquire(ResourceManagerState*s,uint32_t n){if(!s||s->used>s->capacity
    ||n>s->capacity-s->used){if(s)s->rejected++;
    return false;}s->used+=n;return true;}
bool resource_manager_release(ResourceManagerState*s,uint32_t n){if(!s||n>s->used)return false;
    s->used-=n;
    return true;}
