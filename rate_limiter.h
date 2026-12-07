#ifndef RATE_LIMITER_H
#define RATE_LIMITER_H
#include <stdbool.h>
#include <stdint.h>
typedef struct { double capacity,tokens,refill_per_second; uint64_t last_refill_ms; uint64_t rejected; } RateLimiter;
bool rate_limiter_init(RateLimiter *limiter,double capacity,double refill_per_second,uint64_t now_ms);
bool rate_limiter_consume(RateLimiter *limiter,double amount,uint64_t now_ms);
double rate_limiter_available(const RateLimiter *limiter);
#endif
