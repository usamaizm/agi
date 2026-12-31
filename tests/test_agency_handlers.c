#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../planning.h"
#include "../evaluator.h"
#include "../autonomous.h"
#include "../drive.h"
#include "../aspirations.h"
#include "../semantic_web.h"
#include "../cognition.h"
int semantic_web_find(const char* w){(void)w;return -1;}
const web_node* semantic_web_node(int i){(void)i;return NULL;}
Cognition* cognition_module_state(void){return NULL;}
void cognition_perceive(Cognition* c,const char* i){(void)c;(void)i;}
void cognition_cycle(Cognition* c){(void)c;}
static Message msg_req(const void* p, size_t n){ Message m; memset(&m,0,sizeof m);
    m.type=MSG_REQUEST; m.from_port=-1; m.size=n; memcpy(m.data,p,n); return m; }
int main(void){
 /* planning: create/next/result with token, stale rejected */
 planning_init();
 PlanningCmdMsg pc; memset(&pc,0,sizeof pc); pc.magic=PLANNING_CMD_MAGIC; pc.op=PLANNING_CMD_CREATE;
     strcpy(pc.target_word,"truth");
 Message m=msg_req(&pc,sizeof pc); assert(planning_handle_message(&m)==0);
 assert(planning_get()->plan_count==1);
 pc.op=PLANNING_CMD_NEXT; pc.target_word[0]=0; m=msg_req(&pc,sizeof pc);
     assert(planning_handle_message(&m)==0);
 unsigned long long tok=planning_offer_token(0); assert(tok!=0);
 pc.op=PLANNING_CMD_RESULT; pc.plan_idx=0; pc.succeeded=1; pc.offer_token=tok+999;
     m=msg_req(&pc,sizeof pc);
 assert(planning_handle_message(&m)==-1); assert(planning_get()->plans[0].current_step==0);
 pc.offer_token=tok; m=msg_req(&pc,sizeof pc); assert(planning_handle_message(&m)==0);
 pc.magic=0; m=msg_req(&pc,sizeof pc); assert(planning_handle_message(&m)==-1);
 pc.magic=PLANNING_CMD_MAGIC; pc.op=PLANNING_CMD_CANCEL; m=msg_req(&pc,sizeof pc);
     m.is_remote=1; assert(planning_handle_message(&m)==-1);
 /* evaluator set+score */
 evaluator_init(evaluator_module_state());
 EvaluatorCmdMsg ec; memset(&ec,0,sizeof ec); ec.magic=EVALUATOR_CMD_MAGIC;
     ec.op=EVALUATOR_CMD_SCORE;
 m=msg_req(&ec,sizeof ec); assert(evaluator_handle_message(&m)==-1); /* nothing reportable */
 ec.op=EVALUATOR_CMD_SET; strcpy(ec.name,"accuracy"); ec.value=0.8f; ec.weight=1.0f;
     m=msg_req(&ec,sizeof ec); assert(evaluator_handle_message(&m)==0);
 ec.op=EVALUATOR_CMD_SCORE; m=msg_req(&ec,sizeof ec); assert(evaluator_handle_message(&m)==0);
 assert(evaluator_module_state()->evaluation_count==1);
 /* autonomous add/stop, never start */
 autonomous_init(autonomous_module_state());
 AutonomousCmdMsg ac; memset(&ac,0,sizeof ac); ac.magic=AUTONOMOUS_CMD_MAGIC;
     ac.op=AUTONOMOUS_CMD_ADD_FILE; strcpy(ac.filename,"notes.txt");
 m=msg_req(&ac,sizeof ac); assert(autonomous_handle_message(&m)==0);
     assert(autonomous_module_state()->file_count==1);
 m=msg_req(&ac,sizeof ac); assert(autonomous_handle_message(&m)==-1); /* duplicate */
 ac.op=AUTONOMOUS_CMD_STOP; m=msg_req(&ac,sizeof ac); assert(autonomous_handle_message(&m)==0);
     assert(autonomous_module_state()->running==0);
 /* drive update active only */
 drive_init(drive_module_state());
 DriveReportMsg dr; memset(&dr,0,sizeof dr); dr.type=APPETITE_CURIOSITY;
     strcpy(dr.name,"curiosity");
 dr.current=0.2f; dr.target=0.8f; dr.threshold=0.5f; dr.decay=0.1f; dr.active=1;
 Message nm; memset(&nm,0,sizeof nm); nm.type=MSG_NOTIFY; nm.size=sizeof dr;
     memcpy(nm.data,&dr,sizeof dr);
 assert(drive_handle_message(&nm)==0);
 DriveCmdMsg dc; memset(&dc,0,sizeof dc); dc.magic=DRIVE_CMD_MAGIC; dc.op=DRIVE_CMD_UPDATE;
     dc.type=APPETITE_CURIOSITY; dc.value=0.9f;
 m=msg_req(&dc,sizeof dc); assert(drive_handle_message(&m)==0);
 assert(drive_module_state()->drives[APPETITE_CURIOSITY].current==0.9f);
 dc.type=APPETITE_HUNGER; m=msg_req(&dc,sizeof dc); assert(drive_handle_message(&m)==-1);
 /* aspirations add */
 aspirations_init(aspirations_module_state());
 AspirationsCmdMsg sc; memset(&sc,0,sizeof sc); sc.magic=ASPIRATIONS_CMD_MAGIC;
     sc.op=ASPIRATIONS_CMD_ADD; strcpy(sc.goal,"finish AGI");
 m=msg_req(&sc,sizeof sc); assert(aspirations_handle_message(&m)==0);
     assert(aspirations_module_state()->aspiration_count==1);
 sc.goal[0]=0; m=msg_req(&sc,sizeof sc); assert(aspirations_handle_message(&m)==-1);
 printf("test_agency_handlers: OK\n"); return 0;
}
