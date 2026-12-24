#include "task_executor.h"
#include <string.h>
void task_executor_init(TaskExecutor*e){if(e){memset(e,0,sizeof(*e));e->next_id=1;}}
static bool task_id_in_use(const TaskExecutor*e,uint32_t id){
 for(size_t i=0;i<e->count;i++)if(e->tasks[i].id==id)return true;
 return false;
}
static uint32_t task_id_allocate(TaskExecutor*e){
 for(size_t attempt=0;attempt<=TASK_EXECUTOR_CAPACITY;attempt++){
  uint32_t id=e->next_id++;
  if(e->next_id==0)e->next_id=1;
  if(id!=0&&!task_id_in_use(e,id))return id;
 }
 return 0;
}
uint32_t task_executor_submit(TaskExecutor*e,const char*p,uint64_t d,unsigned m){if(!e||!p||!p[0]||strlen(p)>=TASK_EXECUTOR_TEXT||e->count==TASK_EXECUTOR_CAPACITY||!m){if(e)e->rejected++;return 0;}ExecTask t={0};t.id=task_id_allocate(e);if(!t.id){e->rejected++;return 0;}memcpy(t.payload,p,strlen(p)+1);t.deadline_ms=d;t.max_attempts=m;t.status=EXEC_TASK_QUEUED;e->tasks[e->count++]=t;return t.id;}
const ExecTask*task_executor_get(const TaskExecutor*e,uint32_t id){if(!e||!id)return NULL;for(size_t i=0;i<e->count;i++)if(e->tasks[i].id==id)return &e->tasks[i];return NULL;}
bool task_executor_cancel(TaskExecutor*e,uint32_t id){if(!e||!id)return false;for(size_t i=0;i<e->count;i++)if(e->tasks[i].id==id&&(e->tasks[i].status==EXEC_TASK_QUEUED||e->tasks[i].status==EXEC_TASK_RUNNING)){e->tasks[i].status=EXEC_TASK_CANCELLED;return true;}return false;}
int task_executor_run_one(TaskExecutor*e,uint64_t now,TaskExecuteFn fn,void*ctx){if(!e||!fn)return -1;for(size_t i=0;i<e->count;i++){ExecTask*t=&e->tasks[i];if(t->status!=EXEC_TASK_QUEUED)continue;if(t->deadline_ms&&now>t->deadline_ms){t->status=EXEC_TASK_FAILED;t->last_result=-2;return -2;}t->status=EXEC_TASK_RUNNING;t->attempts++;int rc=fn(ctx,t->payload);t->last_result=rc;if(rc==0)t->status=EXEC_TASK_SUCCEEDED;else if(t->attempts<t->max_attempts)t->status=EXEC_TASK_QUEUED;else t->status=EXEC_TASK_FAILED;return rc;}return 0;}

bool task_executor_forget(TaskExecutor*e,uint32_t id){
 if(!e||!id)return false;
 for(size_t i=0;i<e->count;i++){
  ExecTask*t=&e->tasks[i];
  if(t->id!=id)continue;
  if(t->status==EXEC_TASK_QUEUED||t->status==EXEC_TASK_RUNNING)return false;
  if(i+1<e->count)
   memmove(&e->tasks[i],&e->tasks[i+1],(e->count-i-1)*sizeof(e->tasks[0]));
  e->count--;
  memset(&e->tasks[e->count],0,sizeof(e->tasks[0]));
  return true;
 }
 return false;
}
