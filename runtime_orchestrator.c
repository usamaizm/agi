#include "runtime_orchestrator.h"
#include <string.h>
static int copy_name(char *dst,size_t cap,const char *src){size_t n;if(!src||(n=strlen(src))==0||n>=cap)return 0;memcpy(dst,src,n+1);return 1;}
void runtime_orchestrator_init(RuntimeOrchestrator*r){if(r){memset(r,0,sizeof(*r));r->status=RUNTIME_STOPPED;}}
int runtime_orchestrator_register(RuntimeOrchestrator*r,const char*n,void*c,RuntimeStartFn a,RuntimeStepFn b,RuntimeStopFn z){
 if(!r||r->status!=RUNTIME_STOPPED||r->count==RUNTIME_ORCHESTRATOR_MAX||(!a&&!b&&!z))return -1;
 for(size_t i=0;i<r->count;i++)if(strcmp(r->components[i].name,n?n:"")==0)return -1;
 RuntimeComponent x={0};if(!copy_name(x.name,sizeof x.name,n))return -1;x.context=c;x.start=a;x.step=b;x.stop=z;r->components[r->count++]=x;return (int)(r->count-1);
}
void runtime_orchestrator_stop(RuntimeOrchestrator*r){if(!r)return;for(size_t i=r->count;i>0;i--){RuntimeComponent*c=&r->components[i-1];if(c->started){if(c->stop)c->stop(c->context);c->started=false;}}r->status=RUNTIME_STOPPED;}
int runtime_orchestrator_start(RuntimeOrchestrator*r){
 if(!r||r->status!=RUNTIME_STOPPED)return -1;
 for(size_t i=0;i<r->count;i++){RuntimeComponent*c=&r->components[i];int rc=c->start?c->start(c->context):0;if(rc){c->last_error=rc;r->failed_index=i;r->status=RUNTIME_FAILED;runtime_orchestrator_stop(r);r->status=RUNTIME_FAILED;return rc;}c->started=true;}
 r->status=RUNTIME_RUNNING;return 0;
}
int runtime_orchestrator_step(RuntimeOrchestrator*r){if(!r||r->status!=RUNTIME_RUNNING)return -1;for(size_t i=0;i<r->count;i++){RuntimeComponent*c=&r->components[i];int rc=c->step?c->step(c->context):0;if(rc){c->last_error=rc;r->failed_index=i;r->status=RUNTIME_FAILED;runtime_orchestrator_stop(r);r->status=RUNTIME_FAILED;return rc;}}return 0;}
