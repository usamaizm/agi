#include "circuit_breaker.h"
#include "rate_limiter.h"
#include "idempotency_store.h"
#include "trace_context.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 CircuitBreaker cb;assert(circuit_breaker_init(&cb,2,100));
 assert(circuit_breaker_allow(&cb,10));circuit_breaker_failure(&cb,10);
 circuit_breaker_failure(&cb,20);assert(cb.state==CIRCUIT_OPEN);
 assert(!circuit_breaker_allow(&cb,119));assert(circuit_breaker_allow(&cb,120));
 assert(cb.state==CIRCUIT_HALF_OPEN&&!circuit_breaker_allow(&cb,120));
 circuit_breaker_success(&cb);assert(cb.state==CIRCUIT_CLOSED&&cb.failures==0);
 RateLimiter rl;assert(rate_limiter_init(&rl,5,2,1000));
 assert(rate_limiter_consume(&rl,4,1000));assert(!rate_limiter_consume(&rl,2,1000));
 assert(rate_limiter_consume(&rl,2,2000));assert(rate_limiter_available(&rl)>0.9);
 IdempotencyStore is;idempotency_store_init(&is);
 assert(idempotency_begin(&is,"request-1","payload-A")==IDEMPOTENCY_NEW);
 assert(idempotency_begin(&is,"request-1","payload-A")==IDEMPOTENCY_IN_PROGRESS);
 assert(idempotency_begin(&is,"request-1","payload-B")==IDEMPOTENCY_CONFLICT);
 assert(idempotency_finish(&is,"request-1",true,"result-1"));
 assert(idempotency_begin(&is,"request-1","payload-A")==IDEMPOTENCY_REPLAY);
 TraceContext tr;assert(trace_context_init(&tr,"trace-abc"));
 uint32_t root=trace_span_start(&tr,0,"request",100);
 uint32_t child=trace_span_start(&tr,root,"tool-call",115);
 assert(root&&child&&!trace_span_start(&tr,999,"orphan",120));
 assert(trace_span_finish(&tr,child,true,145));
 uint64_t duration=0;assert(trace_span_duration(trace_span_get(&tr,child),&duration)&&duration==30);
 assert(!trace_span_finish(&tr,child,true,150));
 puts("resilience primitive tests passed");return 0;
}
