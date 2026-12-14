#include "circuit_breaker.h"
#include "rate_limiter.h"
#include "idempotency_store.h"
#include "trace_context.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <pthread.h>
#include <sys/stat.h>
typedef struct {
    IdempotencyStore *store;
    IdempotencyDecision decision;
} IdempotencyThreadArg;

static void *idempotency_begin_thread(void *context) {
    IdempotencyThreadArg *arg = context;
    arg->decision = idempotency_begin(arg->store, "parallel-key", "same-body");
    return NULL;
}
#endif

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
 IdempotencyEntry copied;assert(idempotency_get_copy(&is,"request-1",&copied));
 assert(copied.status==IDEMPOTENCY_SUCCEEDED&&strcmp(copied.result,"result-1")==0);
#ifndef _WIN32
 const char *journal_path="test-idempotency-store.journal";remove(journal_path);
 IdempotencyStore persisted;assert(idempotency_store_open(&persisted,journal_path));
#ifndef _WIN32
 struct stat journal_stat;assert(stat(journal_path,&journal_stat)==0);
 assert((journal_stat.st_mode&0777)==0600);
#endif
 assert(idempotency_begin_durable(&is,"must-not-run","memory-store")==
        IDEMPOTENCY_IO_ERROR);
 assert(idempotency_begin_durable(&persisted,"close-race-key","close-race-body")==
        IDEMPOTENCY_NEW);
 idempotency_store_close(&persisted);
 assert(!idempotency_finish(&persisted,"close-race-key",true,"must-not-succeed"));
 assert(idempotency_store_open(&persisted,journal_path));
 assert(idempotency_begin(&persisted,"close-race-key","close-race-body")==
        IDEMPOTENCY_IN_PROGRESS);
 assert(idempotency_begin(&persisted,"durable-key","body-v1")==IDEMPOTENCY_NEW);
 assert(idempotency_finish(&persisted,"durable-key",true,"durable-result"));
 assert(idempotency_begin(&persisted,"pending-key","body-v2")==IDEMPOTENCY_NEW);
 idempotency_store_close(&persisted);
 IdempotencyStore restored;assert(idempotency_store_open(&restored,journal_path));
 assert(idempotency_begin(&restored,"durable-key","body-v1")==IDEMPOTENCY_REPLAY);
 assert(idempotency_begin(&restored,"pending-key","body-v2")==IDEMPOTENCY_IN_PROGRESS);
 IdempotencyEntry durable_copy;assert(idempotency_get_copy(&restored,"durable-key",&durable_copy));
 assert(durable_copy.status==IDEMPOTENCY_SUCCEEDED&&strcmp(durable_copy.result,"durable-result")==0);
 idempotency_store_close(&restored);
 {FILE *tail=fopen(journal_path,"ab");assert(tail);assert(fputs("partial-record",tail)>=0);assert(fclose(tail)==0);}
 IdempotencyStore corrupted;assert(!idempotency_store_open(&corrupted,journal_path));
 remove(journal_path);
 IdempotencyStore concurrent;idempotency_store_init(&concurrent);
 pthread_t workers[16];IdempotencyThreadArg args[16];size_t new_count=0,in_progress_count=0;
 for(size_t i=0;i<16;i++){args[i].store=&concurrent;args[i].decision=IDEMPOTENCY_CONFLICT;
   assert(pthread_create(&workers[i],NULL,idempotency_begin_thread,&args[i])==0);}
 for(size_t i=0;i<16;i++){assert(pthread_join(workers[i],NULL)==0);
   if(args[i].decision==IDEMPOTENCY_NEW)new_count++;
   else if(args[i].decision==IDEMPOTENCY_IN_PROGRESS)in_progress_count++;}
 assert(new_count==1&&in_progress_count==15);
#endif
 TraceContext tr;assert(trace_context_init(&tr,"trace-abc"));
 uint32_t root=trace_span_start(&tr,0,"request",100);
 uint32_t child=trace_span_start(&tr,root,"tool-call",115);
 assert(root&&child&&!trace_span_start(&tr,999,"orphan",120));
 assert(trace_span_finish(&tr,child,true,145));
 uint64_t duration=0;assert(trace_span_duration(trace_span_get(&tr,child),&duration)&&duration==30);
 assert(!trace_span_finish(&tr,child,true,150));
 puts("resilience primitive tests passed");return 0;
}
