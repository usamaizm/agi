#include "cognition_persistence.h"
#include "secure_io.h"

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

/* Version 2 added scored-prediction counters. Version 3 appends goal/plan
 * lifecycle and bounded agency state. Version 4 appends a fixed decision
 * ledger, including explicit abstentions and verified action outcomes. */
#define COG_SNAPSHOT_VERSION 4u
#define COG_SNAPSHOT_VERSION_MIN 1u
#define COG_SNAPSHOT_LIMIT 32768u

typedef struct { unsigned char *p; size_t n; size_t at; int bad; } Writer;
typedef struct { const unsigned char *p; size_t n; size_t at; int bad; } Reader;

static void put_bytes(Writer *w, const void *src, size_t n) {
    if (w->bad || n > w->n - w->at) { w->bad = 1; return; }
    memcpy(w->p + w->at, src, n); w->at += n;
}
static void put_u32(Writer *w, uint32_t v) {
    unsigned char b[4] = {(unsigned char)v,(unsigned char)(v>>8),(unsigned char)(v>>16),
        (unsigned char)(v>>24)};
    put_bytes(w, b, sizeof b);
}
static void put_i64(Writer *w, int64_t v) {
    uint64_t u = (uint64_t)v; unsigned char b[8];
    for (unsigned i=0;i<8;i++) b[i]=(unsigned char)(u>>(i*8));
    put_bytes(w,b,sizeof b);
}
static void put_float(Writer *w, float v) {
    uint32_t bits=0; memcpy(&bits,&v,sizeof bits); put_u32(w,bits);
}
static void get_bytes(Reader *r, void *dst, size_t n) {
    if (r->bad || n > r->n-r->at) { r->bad=1; return; }
    memcpy(dst,r->p+r->at,n); r->at+=n;
}
static uint32_t get_u32(Reader *r) {
    unsigned char b[4]={0}; get_bytes(r,b,4);
    return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
}
static int64_t get_i64(Reader *r) {
    unsigned char b[8]={0}; uint64_t v=0; get_bytes(r,b,8);
    for(unsigned i=0;i<8;i++) v|=(uint64_t)b[i]<<(i*8);
    return (int64_t)v;
}
static float get_float(Reader *r) {
    uint32_t bits=get_u32(r); float v=0; memcpy(&v,&bits,sizeof v); return v;
}
static uint32_t checksum(const unsigned char *p,size_t n) {
    uint32_t h=2166136261u;
    for(size_t i=0;i<n;i++){h^=p[i];h*=16777619u;}
    return h;
}
static void encode(Writer *w,const Cognition *c) {
#define I(x) put_u32(w,(uint32_t)(int32_t)(x))
#define L(x) put_i64(w,(int64_t)(x))
#define F(x) put_float(w,(x))
#define S(x) put_bytes(w,(x),sizeof(x))
    I(c->concept_count);
    for(int i=0;i<MAX_CONCEPTS;i++){S(c->concepts[i].name);I(c->concepts[i].type);
        F(c->concepts[i].activation);L(c->concepts[i].last_observed);}
    I(c->relation_count);
    for(int i=0;i<MAX_RELATIONS;i++){S(c->relations[i].from);S(c->relations[i].to);
        F(c->relations[i].strength);S(c->relations[i].type);I(c->relations[i].observed);}
    I(c->hypo_count);
    for(int i=0;i<MAX_HYPOS;i++){S(c->hypotheses[i].hypothesis);F(c->hypotheses[i].confidence);
        I(c->hypotheses[i].supporting);I(c->hypotheses[i].contradicting);
        L(c->hypotheses[i].created);I(c->hypotheses[i].tested);}
    I(c->goal_count);
    for(int i=0;i<MAX_PLANS;i++){S(c->goals[i].goal_text);F(c->goals[i].priority);
        I(c->goals[i].active);L(c->goals[i].created);}
    I(c->plan_count);
    for(int i=0;i<MAX_PLANS;i++){for(int j=0;j<6;j++){S(c->plans[i].steps[j].step_text);
        F(c->plans[i].steps[j].value);}I(c->plans[i].step_count);F(c->plans[i].expected_value);
        L(c->plans[i].created);}
    I(c->behavior_count);
    for(int i=0;i<MAX_BEHAVIORS;i++){S(c->behaviors[i].action);F(c->behaviors[i].utility);
        I(c->behaviors[i].times_used);I(c->behaviors[i].times_succeeded);}
    F(c->curiosity_level);F(c->learning_rate);L(c->last_update);
    S(c->last_observation);S(c->last_prediction);F(c->prediction_accuracy);
    I(c->predictions_scored);I(c->predictions_correct);
    I(c->cycles);F(c->appreciation);
    L(c->profile_perceive_us);L(c->profile_learn_us);L(c->profile_wm_us);
    L(c->profile_episodic_us);L(c->profile_curiosity_us);L(c->profile_reason_us);
    L(c->profile_counterfactual_us);L(c->profile_goal_us);L(c->profile_plan_us);
    L(c->profile_act_us);L(c->profile_total_us);
    I(c->agency_enabled);I(c->agency_paused);I(c->agency_budget);I(c->agency_actions);
    for(int i=0;i<MAX_PLANS;i++) I(c->goals[i].status);
    for(int i=0;i<MAX_PLANS;i++){I(c->plans[i].current_step);I(c->plans[i].status);}
    I(c->agency_decision_count);I(c->agency_decision_next);
    put_i64(w,(int64_t)c->agency_decision_sequence);
    for(int i=0;i<COG_AGENCY_DECISION_HISTORY;i++) {
        const CognAgencyDecision* d = &c->agency_decisions[i];
        I(d->kind);I(d->reason);I(d->outcome);I(d->goal_index);
        I(d->step_index);I(d->budget_before);I(d->budget_after);
        put_i64(w,(int64_t)d->sequence);put_i64(w,d->cycle);
        F(d->goal_priority);S(d->action);S(d->rationale);
    }
#undef I
#undef L
#undef F
#undef S
}
static void decode(Reader *r,Cognition *c,uint32_t version) {
#define I(x) (x)=(int32_t)get_u32(r)
#define L(x) (x)=(long)get_i64(r)
#define F(x) (x)=get_float(r)
#define S(x) get_bytes(r,(x),sizeof(x))
    I(c->concept_count);
    for(int i=0;i<MAX_CONCEPTS;i++){S(c->concepts[i].name);I(c->concepts[i].type);
        F(c->concepts[i].activation);L(c->concepts[i].last_observed);}
    I(c->relation_count);
    for(int i=0;i<MAX_RELATIONS;i++){S(c->relations[i].from);S(c->relations[i].to);
        F(c->relations[i].strength);S(c->relations[i].type);I(c->relations[i].observed);}
    I(c->hypo_count);
    for(int i=0;i<MAX_HYPOS;i++){S(c->hypotheses[i].hypothesis);F(c->hypotheses[i].confidence);
        I(c->hypotheses[i].supporting);I(c->hypotheses[i].contradicting);
        L(c->hypotheses[i].created);I(c->hypotheses[i].tested);}
    I(c->goal_count);
    for(int i=0;i<MAX_PLANS;i++){S(c->goals[i].goal_text);F(c->goals[i].priority);
        I(c->goals[i].active);L(c->goals[i].created);}
    I(c->plan_count);
    for(int i=0;i<MAX_PLANS;i++){for(int j=0;j<6;j++){S(c->plans[i].steps[j].step_text);
        F(c->plans[i].steps[j].value);}I(c->plans[i].step_count);F(c->plans[i].expected_value);
        L(c->plans[i].created);}
    I(c->behavior_count);
    for(int i=0;i<MAX_BEHAVIORS;i++){S(c->behaviors[i].action);F(c->behaviors[i].utility);
        I(c->behaviors[i].times_used);I(c->behaviors[i].times_succeeded);}
    F(c->curiosity_level);F(c->learning_rate);L(c->last_update);
    S(c->last_observation);S(c->last_prediction);F(c->prediction_accuracy);
    if (version >= 2) {
        I(c->predictions_scored);I(c->predictions_correct);
    } else {
        /* v1 files carry no counters (Milestone B gap): they load
         * as 0 rather than failing the load. */
        c->predictions_scored = 0;
        c->predictions_correct = 0;
    }
    I(c->cycles);F(c->appreciation);
    L(c->profile_perceive_us);L(c->profile_learn_us);L(c->profile_wm_us);
    L(c->profile_episodic_us);L(c->profile_curiosity_us);L(c->profile_reason_us);
    L(c->profile_counterfactual_us);L(c->profile_goal_us);L(c->profile_plan_us);
    L(c->profile_act_us);L(c->profile_total_us);
    if(version>=3){
        I(c->agency_enabled);I(c->agency_paused);I(c->agency_budget);I(c->agency_actions);
        for(int i=0;i<MAX_PLANS;i++) I(c->goals[i].status);
        for(int i=0;i<MAX_PLANS;i++){I(c->plans[i].current_step);I(c->plans[i].status);}
    } else {
        for(int i=0;i<c->goal_count;i++) c->goals[i].status=c->goals[i].active?1:0;
        for(int i=0;i<c->plan_count;i++){c->plans[i].current_step=0;c->plans[i].status=1;}
    }
    if(version>=4) {
        I(c->agency_decision_count);I(c->agency_decision_next);
        c->agency_decision_sequence=(uint64_t)get_i64(r);
        for(int i=0;i<COG_AGENCY_DECISION_HISTORY;i++) {
            CognAgencyDecision* d = &c->agency_decisions[i];
            I(d->kind);I(d->reason);I(d->outcome);I(d->goal_index);
            I(d->step_index);I(d->budget_before);I(d->budget_after);
            d->sequence=(uint64_t)get_i64(r);d->cycle=get_i64(r);
            F(d->goal_priority);S(d->action);S(d->rationale);
        }
    }
#undef I
#undef L
#undef F
#undef S
}
static int valid(Cognition *c) {
    if(c->concept_count<0||c->concept_count>MAX_CONCEPTS||
       c->relation_count<0||c->relation_count>MAX_RELATIONS||
       c->hypo_count<0||c->hypo_count>MAX_HYPOS||
       c->goal_count<0||c->goal_count>MAX_PLANS||
       c->plan_count<0||c->plan_count>MAX_PLANS||
       c->behavior_count<0||c->behavior_count>MAX_BEHAVIORS||
       c->agency_decision_count<0||c->agency_decision_count>COG_AGENCY_DECISION_HISTORY||
       c->agency_decision_next<0||c->agency_decision_next>=COG_AGENCY_DECISION_HISTORY||
       c->agency_decision_sequence>(uint64_t)INT64_MAX||
       (c->agency_decision_count<COG_AGENCY_DECISION_HISTORY &&
        c->agency_decision_next!=c->agency_decision_count)||
       (c->agency_decision_count<COG_AGENCY_DECISION_HISTORY &&
        c->agency_decision_sequence!=(uint64_t)c->agency_decision_count)) return 0;
    if(c->agency_enabled<0||c->agency_enabled>1||c->agency_paused<0||c->agency_paused>1
        ||c->agency_budget<0||c->agency_budget>64||c->agency_actions<0) return 0;
    if(c->predictions_scored<0||c->predictions_correct<0||
       c->predictions_correct>c->predictions_scored) return 0;
    for(int i=0;i<MAX_CONCEPTS;i++) if(c->concepts[i].type<PERCEPT_OBJECT
        ||c->concepts[i].type>PERCEPT_SELF||!isfinite(c->concepts[i].activation)) return 0;
    for(int i=0;i<MAX_RELATIONS;i++) if(!isfinite(c->relations[i].strength)) return 0;
    for(int i=0;i<MAX_HYPOS;i++) if(!isfinite(c->hypotheses[i].confidence)) return 0;
    for(int i=0;i<MAX_PLANS;i++) if(c->goals[i].status<0||c->goals[i].status>4
        ||c->plans[i].current_step<0||c->plans[i].current_step>6||c->plans[i].status<0
        ||c->plans[i].status>4) return 0;
    for(int i=0;i<MAX_PLANS;i++) {
        if(c->plans[i].step_count<0||c->plans[i].step_count>6
            ||!isfinite(c->plans[i].expected_value)) return 0;
        for(int j=0;j<6;j++) if(!isfinite(c->plans[i].steps[j].value)) return 0;
    }
    for(int i=0;i<MAX_BEHAVIORS;i++) if(!isfinite(c->behaviors[i].utility)) return 0;
    for(int i=0;i<COG_AGENCY_DECISION_HISTORY;i++) {
        const CognAgencyDecision* d=&c->agency_decisions[i];
        if(d->kind<COG_AGENCY_DECISION_NONE||d->kind>COG_AGENCY_DECISION_ABSTAIN||
           d->reason<COG_AGENCY_REASON_NONE||d->reason>COG_AGENCY_REASON_POLICY_DENIED||
           d->outcome<COG_AGENCY_OUTCOME_NONE||d->outcome>COG_AGENCY_OUTCOME_ABSTAINED||
           d->goal_index < -1 || d->goal_index >= MAX_PLANS ||
           d->step_index < -1 || d->step_index >= 6 ||
           d->budget_before<0||d->budget_before>64||d->budget_after<0||d->budget_after>64||
           d->sequence>c->agency_decision_sequence||d->cycle<0||
           !isfinite(d->goal_priority)||d->goal_priority<0.0f||d->goal_priority>1.0f) return 0;
    }
    return isfinite(c->curiosity_level)&&isfinite(c->learning_rate)&&
           isfinite(c->prediction_accuracy)&&isfinite(c->appreciation);
}
static void force_terminators(Cognition *c) {
    for(int i=0;i<MAX_CONCEPTS;i++) c->concepts[i].name[sizeof c->concepts[i].name-1]=0;
    for(int i=0;i<MAX_RELATIONS;i++){c->relations[i].from[sizeof c->relations[i].from-1]=0;
        c->relations[i].to[sizeof c->relations[i].to-1]=0;
        c->relations[i].type[sizeof c->relations[i].type-1]=0;}
    for (int i = 0; i < MAX_HYPOS; i++)
        c->hypotheses[i].hypothesis[sizeof c->hypotheses[i].hypothesis - 1] = 0;
    for(int i=0;i<MAX_PLANS;i++){c->goals[i].goal_text[sizeof c->goals[i].goal_text-1]=0;
        for (int j = 0; j < 6; j++)
            c->plans[i].steps[j].step_text[sizeof c->plans[i].steps[j].step_text - 1] = 0;
    }
    for(int i=0;i<MAX_BEHAVIORS;i++) c->behaviors[i].action[sizeof c->behaviors[i].action-1]=0;
    c->last_observation[sizeof c->last_observation-1]=0;
    c->last_prediction[sizeof c->last_prediction-1]=0;
    for(int i=0;i<COG_AGENCY_DECISION_HISTORY;i++) {
        c->agency_decisions[i].action[sizeof c->agency_decisions[i].action-1]=0;
        c->agency_decisions[i].rationale[sizeof c->agency_decisions[i].rationale-1]=0;
    }
}
int cognition_save(const Cognition *c,const char *path) {
    if(!c||!path||sizeof(float)!=4||!valid((Cognition*)c)) return -1;
    unsigned char payload[COG_SNAPSHOT_LIMIT]; Writer w={payload,sizeof payload,0,0};
    encode(&w,c); if(w.bad||w.at>UINT32_MAX) return -1;
    size_t path_len=strlen(path);
    char *tmp=(char*)malloc(path_len+5); if(!tmp) return -1;
    memcpy(tmp,path,path_len); memcpy(tmp+path_len,".tmp",5);
    FILE *f=agi_open_private_temp(tmp); if(!f){free(tmp);return -1;}
    const unsigned char magic[8]={'A','G','I','C','O','G','N','1'};
    unsigned char header[20]; Writer h={header,sizeof header,0,0};
    put_bytes(&h,magic,8);put_u32(&h,COG_SNAPSHOT_VERSION);put_u32(&h,(uint32_t)w.at);put_u32(&h,
        checksum(payload,w.at));
    int ok=fwrite(header,1,sizeof header,f)==sizeof header &&
           fwrite(payload,1,w.at,f)==w.at && fflush(f)==0;
#ifdef _WIN32
    if(ok && _commit(_fileno(f)) != 0) ok=0;
#else
    if(ok && fsync(fileno(f)) != 0) ok=0;
#endif
    if(fclose(f)!=0) ok=0;
    #ifdef _WIN32
    if(ok && !MoveFileExA(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) ok=0;
#else
    if(ok && rename(tmp,path)!=0) ok=0;
#endif
    if(!ok) remove(tmp);
    free(tmp); return ok?0:-1;
}
int cognition_load(Cognition *c,const char *path) {
    if(!c||!path||sizeof(float)!=4) return -1;
    FILE *f=fopen(path,"rb"); if(!f) return -1;
    unsigned char header[20]={0},magic[8]={0},payload[COG_SNAPSHOT_LIMIT];
    int ok=fread(header,1,sizeof header,f)==sizeof header;
    Reader h={header,sizeof header,0,0}; get_bytes(&h,magic,8);
    uint32_t version=get_u32(&h),length=get_u32(&h),sum=get_u32(&h);
    if(!ok||memcmp(magic,"AGICOGN1",8)!=0||version<COG_SNAPSHOT_VERSION_MIN
        ||version>COG_SNAPSHOT_VERSION||length>sizeof payload) ok=0;
    if(ok && fread(payload,1,length,f)!=length) ok=0;
    if(ok && fgetc(f)!=EOF) ok=0;
    if(fclose(f)!=0) ok=0;
    if(!ok||checksum(payload,length)!=sum) return -1;
    Cognition candidate; memset(&candidate,0,sizeof candidate);
    Reader r={payload,length,0,0}; decode(&r,&candidate,version); force_terminators(&candidate);
    if(r.bad||r.at!=length||!valid(&candidate)) return -1;
    *c=candidate; return 0;
}
