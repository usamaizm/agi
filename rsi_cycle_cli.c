#include "rsi_cycle_cli.h"
#include <string.h>
static int baseline(void* ctx,int id,double* out){(void)ctx;(void)id;*out=0.50;return 1;}
static int candidate(void* ctx,int id,double* out){(void)ctx;(void)id;*out=0.90;return 1;}
int rsi_cycle_cli_run(RsiCycleCliReport* report){
    if(!report) return -1;
    memset(report,0,sizeof(*report));
    if(!os_sandbox_available()) return 0;
    RsiLoop loop; RsiSelfMod self;
    rsi_loop_init(&loop); rsi_selfmod_init(&self);
    if(rsi_selfmod_add_slot(&self,"demo_knob",10,0)!=0) return -1;
    if(rsi_selfmod_add_slot(&self,"promotion_bar",1,1)!=0) return -1;
    report->slot_before=10;
    RsiSelfModChange change; memset(&change,0,sizeof(change));
    strncpy(change.name,"demo_knob",sizeof(change.name)-1);
    change.new_value=11;
    static char* true_argv[]={(char*)"/bin/true",NULL};
    int cases[4]={1,2,3,4};
    RsiClosedRequest req; memset(&req,0,sizeof(req));
    req.target="demo_knob"; req.changes=&change; req.change_count=1;
    req.bar.min_gain=0.05; req.bar.max_regressions=0;
    req.bar.min_heldout_samples=4; req.bar.require_sandbox_pass=1;
    req.build_argv=true_argv; req.test_argv=true_argv;
    req.sanitizer_argv=true_argv;
    req.sandbox_policy.timeout_ms=5000;
    req.case_ids=cases; req.case_count=4;
    req.baseline_score=baseline; req.candidate_score=candidate;
    int rc=rsi_closed_run(&loop,&self,&req,&report->result);
    report->ran=1;
    int64_t v=report->slot_before;
    if(rsi_selfmod_get(&self,"demo_knob",&v)==0) report->slot_after=v;
    else report->slot_after=report->slot_before;
    report->kept=(rc==1);
    return rc;
}
