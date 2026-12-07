#include "rate_limiter.h"
#include <math.h>
#include <string.h>
bool rate_limiter_init(RateLimiter*l,double cap,double rate,uint64_t now){if(!l||!isfinite(cap)||!isfinite(rate)||cap<=0||rate<=0)return false;memset(l,0,sizeof(*l));l->capacity=cap;l->tokens=cap;l->refill_per_second=rate;l->last_refill_ms=now;return true;}
bool rate_limiter_consume(RateLimiter*l,double amount,uint64_t now){if(!l||!isfinite(amount)||amount<=0)return false;if(now>l->last_refill_ms){double add=((double)(now-l->last_refill_ms)/1000.0)*l->refill_per_second;l->tokens=fmin(l->capacity,l->tokens+add);l->last_refill_ms=now;}if(amount>l->tokens){l->rejected++;return false;}l->tokens-=amount;return true;}
double rate_limiter_available(const RateLimiter*l){return l?l->tokens:0.0;}
