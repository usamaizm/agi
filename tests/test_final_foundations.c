#include "action_gateway.h"
#include "adapter_registry.h"
#include "durable_journal.h"
#include "learning_evaluator.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int execute(void*c,const char*a,const char*r,char*out,size_t n){(void)c;(void)a;(void)r;snprintf(out,n,"ok");return 0;}
static int adapt(void*c,const void*in,size_t ni,void*out,size_t no){(void)c;if(ni!=sizeof(int)||no<sizeof(int))return -1;*(int*)out=*(const int*)in+1;return 0;}
static bool replay(void*c,uint64_t s,uint32_t t,const unsigned char*p,size_t n){int*x=c;(void)s;assert(t==7&&n==2&&p[0]=='h'&&p[1]=='i');(*x)++;return true;}
int main(void){
 PermissionManager pm;permission_manager_init(&pm);assert(permission_manager_set(&pm,PERMISSION_WRITE,"file",true)==0);assert(permission_manager_set(&pm,PERMISSION_EXECUTE,"file",true)==1);
 SandboxPolicy sb;sandbox_policy_init(&sb,&pm);sb.enabled=true;
 uint64_t now=100;IdempotencyStore ids;idempotency_store_init(&ids);TraceContext tr;assert(trace_context_init(&tr,"t1"));
 ActionGateway g;action_gateway_init(&g,&pm,&sb,NULL,NULL,NULL,&ids,&tr,&now);
 ActionGatewayRequest req={PERMISSION_WRITE,"test","write","file","k1","fp1",0,0};
 char result[128];assert(action_gateway_execute(&g,&req,execute,NULL,result,sizeof(result)));assert(!strcmp(result,"ok"));
 assert(action_gateway_execute(&g,&req,execute,NULL,result,sizeof(result))&&!strcmp(result,"ok")&&g.replayed==1);\n ActionGatewayRequest sensitive={PERMISSION_EXECUTE,"test","execute","file",NULL,NULL,0,0};assert(!action_gateway_execute(&g,&sensitive,execute,NULL,result,sizeof(result)));
 AdapterRegistry ar;adapter_registry_init(&ar);assert(adapter_registry_register(&ar,"inc",1,adapt,NULL));int in=4,out=0;assert(!adapter_registry_invoke(&ar,"inc",0,&in,sizeof(in),&out,sizeof(out)));assert(adapter_registry_invoke(&ar,"inc",1,&in,sizeof(in),&out,sizeof(out))&&out==5);
 LearningEvaluator le;learning_evaluator_init(&le,3,0.1);assert(learning_evaluator_decide(&le,NULL)==LEARNING_HOLD);assert(learning_evaluator_add(&le,1,1.2));assert(learning_evaluator_add(&le,1,1.1));assert(learning_evaluator_add(&le,1,1.3));double delta=0;assert(learning_evaluator_decide(&le,&delta)==LEARNING_PROMOTE&&delta>0.1);
 DurableJournal j;assert(durable_journal_open(&j,"test-journal.tmp"));remove("test-journal.tmp");assert(durable_journal_append(&j,7,"hi",2));int count=0;assert(durable_journal_replay(&j,replay,&count)==1&&count==1);remove("test-journal.tmp");
 puts("final capability foundations passed");return 0;
}