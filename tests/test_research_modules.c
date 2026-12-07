#include "research_modules.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    ProvenanceState p; provenance_init(&p);
    uint32_t pid=provenance_add(&p,RM_SOURCE_OBSERVATION,0.8f,"sensor-1","sample:42");
    assert(pid && provenance_get(&p,pid));
    assert(provenance_set_verified(&p,pid,true));
    assert(provenance_get(&p,pid)->verified);

    KnowledgeStoreState k; knowledge_store_init(&k);
    int a=knowledge_store_put(&k,"sky","color","blue",pid);
    int b=knowledge_store_put(&k,"sky","color","green",pid);
    assert(a==0 && b==1);
    assert(knowledge_store_get(&k,0)->status==RM_ASSERTION_DISPUTED);
    assert(knowledge_store_get(&k,1)->status==RM_ASSERTION_DISPUTED);

    SafetyGateState gate; safety_gate_init(&gate);
    assert(safety_gate_check(&gate,RM_ACTION_READ));
    assert(!safety_gate_check(&gate,RM_ACTION_NETWORK) && gate.denied==1);
    assert(!safety_gate_check(NULL,RM_ACTION_READ));

    EvaluationState ev; evaluation_init(&ev);
    assert(evaluation_record(&ev,"latency_ms",12.5,1)==0);
    assert(evaluation_get(&ev,0)->value==12.5);

    ExperimentState ex; experiment_init(&ex);
    uint32_t eid=experiment_begin(&ex,"cache improves latency",10.0);
    assert(eid && experiment_record_outcome(&ex,eid,8.0));
    assert(!experiment_record_outcome(&ex,eid,7.0));

    PerceptionState ps; perception_init(&ps);
    assert(perception_submit(&ps,1,100,"image","file-adapter","frame-1",true)==0);
    assert(perception_get(&ps,0)->valid);

    PlannerState pl; planner_init(&pl);
    uint32_t first=planner_add(&pl,"collect evidence",0);
    uint32_t second=planner_add(&pl,"evaluate evidence",first);
    assert(first && second && planner_next_ready(&pl)->id==first);
    assert(!planner_set_status(&pl,second,RM_TASK_READY));
    assert(planner_set_status(&pl,first,RM_TASK_DONE));
    assert(planner_set_status(&pl,second,RM_TASK_READY));

    RmUncertainty u;
    assert(uncertainty_set(&u,0.5,0.3,0.7,false));
    assert(!uncertainty_set(&u,0.8,0.9,0.7,true));

    ReflectionState rf; reflection_init(&rf);
    assert(reflection_record(&rf,100,"test run","two tests failed","inspect failures"));

    SimulationState sim; simulation_init(&sim);
    uint32_t sid=simulation_begin(&sim,"queue load model",4.0);
    assert(sid && simulation_complete(&sim,sid,6.0));

    CommunicationState comm; communication_init(&comm);
    assert(communication_send(&comm,"planner","evaluator","run suite"));
    RmMessage msg;
    assert(communication_receive(&comm,&msg));
    assert(msg.id==1 && msg.payload[0]=='r');
    assert(!communication_receive(&comm,&msg));

    ResourceManagerState rm; resource_manager_init(&rm,10);
    assert(resource_manager_acquire(&rm,7));
    assert(!resource_manager_acquire(&rm,4) && rm.rejected==1);
    assert(resource_manager_release(&rm,3) && rm.used==4);
    assert(!resource_manager_release(&rm,5));

    puts("research modules tests passed");
    return 0;
}
