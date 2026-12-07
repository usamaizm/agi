#include "circuit_breaker.h"
#include <string.h>
bool circuit_breaker_init(CircuitBreaker*b,unsigned threshold,uint64_t cooldown){if(!b||!threshold||!cooldown)return false;memset(b,0,sizeof(*b));b->failure_threshold=threshold;b->cooldown_ms=cooldown;b->state=CIRCUIT_CLOSED;return true;}
bool circuit_breaker_allow(CircuitBreaker*b,uint64_t now){if(!b)return false;if(b->state==CIRCUIT_CLOSED)return true;if(b->state==CIRCUIT_OPEN){if(now<b->opened_at_ms||now-b->opened_at_ms<b->cooldown_ms){b->rejected++;return false;}b->state=CIRCUIT_HALF_OPEN;b->probe_in_flight=false;}if(b->state==CIRCUIT_HALF_OPEN){if(b->probe_in_flight){b->rejected++;return false;}b->probe_in_flight=true;return true;}return false;}
void circuit_breaker_success(CircuitBreaker*b){if(!b)return;b->failures=0;if(b->state==CIRCUIT_HALF_OPEN){b->state=CIRCUIT_CLOSED;b->probe_in_flight=false;} }
void circuit_breaker_failure(CircuitBreaker*b,uint64_t now){if(!b)return;if(b->state==CIRCUIT_HALF_OPEN){b->state=CIRCUIT_OPEN;b->opened_at_ms=now;b->probe_in_flight=false;return;}if(b->state==CIRCUIT_CLOSED&&++b->failures>=b->failure_threshold){b->state=CIRCUIT_OPEN;b->opened_at_ms=now;}}
