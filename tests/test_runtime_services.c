#include "runtime_orchestrator.h"
#include "task_executor.h"
#include "permission_manager.h"
#include "sandbox.h"
#include "health_monitor.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { int starts,steps,stops; int fail_step; } Counts;
static int start_cb(void*p){((Counts*)p)->starts++;return 0;}
static int step_cb(void*p){Counts*c=p;c->steps++;return c->fail_step?-7:0;}
static void stop_cb(void*p){((Counts*)p)->stops++;}
static int execute_cb(void*p,const char*payload){int*n=p;(*n)++;return strcmp(payload,"retry")==0&&*n==1?-1:0;}
int main(void){
 RuntimeOrchestrator r;Counts c={0};runtime_orchestrator_init(&r);
 assert(runtime_orchestrator_register(&r,"core",&c,start_cb,step_cb,stop_cb)==0);
 assert(runtime_orchestrator_start(&r)==0&&c.starts==1);
 assert(runtime_orchestrator_step(&r)==0&&c.steps==1);
 runtime_orchestrator_stop(&r);assert(c.stops==1&&r.status==RUNTIME_STOPPED);
 TaskExecutor e;task_executor_init(&e);uint32_t id=task_executor_submit(&e,"retry",100,2);int calls=0;
 assert(id&&task_executor_run_one(&e,1,execute_cb,&calls)==-1);
 assert(task_executor_get(&e,id)->status==EXEC_TASK_QUEUED);
 assert(task_executor_run_one(&e,2,execute_cb,&calls)==0);
 assert(task_executor_get(&e,id)->status==EXEC_TASK_SUCCEEDED&&calls==2);
 /* Terminal records are retained until explicitly acknowledged. */
 uint32_t queued=task_executor_submit(&e,"queued",100,1);
 assert(queued&& !task_executor_forget(&e,queued));
 assert(task_executor_cancel(&e,queued));
 assert(task_executor_forget(&e,queued));
 assert(task_executor_get(&e,queued)==NULL);
 assert(task_executor_forget(&e,id));
 assert(task_executor_get(&e,id)==NULL);
 assert(e.count==0);
 uint32_t ids[TASK_EXECUTOR_CAPACITY];
 for(size_t i=0;i<TASK_EXECUTOR_CAPACITY;i++){
  ids[i]=task_executor_submit(&e,"fill",100,1);
  assert(ids[i]);
 }
 assert(e.count==TASK_EXECUTOR_CAPACITY);
 assert(task_executor_submit(&e,"overflow",100,1)==0&&e.rejected==1);
 assert(task_executor_cancel(&e,ids[0]));
 assert(task_executor_forget(&e,ids[0]));
 assert(e.count==TASK_EXECUTOR_CAPACITY-1);
 uint32_t reused=task_executor_submit(&e,"after-ack",100,1);
 assert(reused&&task_executor_get(&e,reused)->status==EXEC_TASK_QUEUED);
 assert(e.count==TASK_EXECUTOR_CAPACITY);
 assert(!task_executor_forget(&e,UINT32_MAX));
 /* ID allocation skips zero and every live ID when the counter wraps. */
 TaskExecutor wrap;task_executor_init(&wrap);wrap.next_id=UINT32_MAX;
 uint32_t max_id=task_executor_submit(&wrap,"max",0,1);
 uint32_t one_id=task_executor_submit(&wrap,"one",0,1);
 assert(max_id==UINT32_MAX&&one_id==1);
 wrap.next_id=UINT32_MAX;
 uint32_t two_id=task_executor_submit(&wrap,"two",0,1);
 assert(two_id==2&&task_executor_get(&wrap,max_id)&&
        task_executor_get(&wrap,one_id)&&task_executor_get(&wrap,two_id));
 PermissionManager pm;permission_manager_init(&pm);
 assert(!permission_manager_check(&pm,PERMISSION_WRITE,"/tmp/x"));
 assert(permission_manager_set(&pm,PERMISSION_WRITE,"/tmp/x",true)==0);
 assert(permission_manager_check(&pm,PERMISSION_WRITE,"/tmp/x"));
 SandboxPolicy sb;sandbox_policy_init(&sb,&pm);
 assert(sandbox_policy_authorize(&sb,PERMISSION_WRITE,"/tmp/x"));
 assert(!sandbox_policy_authorize(&sb,PERMISSION_EXECUTE,"/bin/sh"));
 HealthMonitor hm;health_monitor_init(&hm);
 assert(health_monitor_register(&hm,"planner",50)==0);
 assert(health_monitor_get(&hm,"planner")->status==HEALTH_UNKNOWN);
 assert(health_monitor_heartbeat(&hm,"planner",100));
 assert(health_monitor_evaluate(&hm,151)==1);
 assert(health_monitor_get(&hm,"planner")->status==HEALTH_STALE);
 puts("runtime services tests passed");return 0;
}
