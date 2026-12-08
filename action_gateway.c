#include "action_gateway.h"
#include <stdio.h>
#include <string.h>
void action_gateway_init(ActionGateway*g,PermissionManager*p,SandboxPolicy*s,ApprovalManager*a,CircuitBreaker*c,RateLimiter*l,IdempotencyStore*i,TraceContext*t,uint64_t*n){if(!g)return;memset(g,0,sizeof(*g));g->permissions=p;g->sandbox=s;g->approvals=a;g->circuit=c;g->limiter=l;g->idempotency=i;g->trace=t;g->now_ms=n;}
static bool deny(ActionGateway*g){if(g)g->denied++;return false;}
bool action_gateway_execute(ActionGateway*g,const ActionGatewayRequest*r,ActionGatewayExecuteFn fn,void*ctx,char*out,size_t cap){
 if(!g||!r||!fn||!out||!cap||!r->requester||!r->action||!r->resource||!g->now_ms)return deny(g);
 out[0]='\0';uint64_t now=*g->now_ms;
 if(!g->permissions||!permission_manager_check(g->permissions,r->permission,r->resource))return deny(g);
 if(!g->sandbox||!sandbox_policy_authorize(g->sandbox,r->permission,r->resource))return deny(g);
 bool approval_required=(r->permission==PERMISSION_EXECUTE||r->permission==PERMISSION_SELF_MODIFY||r->approval_id!=0);if(approval_required){const ApprovalRequest*a=(r->approval_id&&g->approvals)?approval_get(g->approvals,r->approval_id,now):NULL;if(!a||a->status!=APPROVAL_GRANTED||strcmp(a->requester,r->requester)||strcmp(a->action,r->action)||strcmp(a->resource,r->resource))return deny(g);}
 if(g->circuit&&!circuit_breaker_allow(g->circuit,now))return deny(g);
 if(g->limiter&&(!r->rate_cost||!rate_limiter_consume(g->limiter,r->rate_cost,now)))return deny(g);
 if(g->idempotency){
  if(!r->idempotency_key||!r->fingerprint)return deny(g);
  IdempotencyDecision d=idempotency_begin(g->idempotency,r->idempotency_key,r->fingerprint);
  if(d==IDEMPOTENCY_REPLAY){const IdempotencyEntry*e=idempotency_get(g->idempotency,r->idempotency_key);if(!e||e->status!=IDEMPOTENCY_SUCCEEDED||strlen(e->result)>=cap)return deny(g);memcpy(out,e->result,strlen(e->result)+1);g->replayed++;return true;}
  if(d!=IDEMPOTENCY_NEW)return deny(g);
 }
 uint32_t span=0;if(g->trace)span=trace_span_start(g->trace,0,r->action,now);
 int rc=fn(ctx,r->action,r->resource,out,cap);out[cap-1]='\0';
 if(g->trace&&span)trace_span_finish(g->trace,span,rc==0,*g->now_ms);
 if(g->circuit){if(rc==0)circuit_breaker_success(g->circuit);else circuit_breaker_failure(g->circuit,*g->now_ms);}
 if(g->idempotency)idempotency_finish(g->idempotency,r->idempotency_key,rc==0,rc==0?out:"");
 if(rc!=0)return deny(g);
 g->executed++;
 return true;
}