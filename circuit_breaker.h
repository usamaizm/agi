#ifndef CIRCUIT_BREAKER_H
#define CIRCUIT_BREAKER_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { CIRCUIT_CLOSED=0, CIRCUIT_OPEN, CIRCUIT_HALF_OPEN } CircuitState;
typedef struct { CircuitState state; unsigned failure_threshold,failures; uint64_t cooldown_ms,opened_at_ms; bool probe_in_flight; uint64_t rejected; } CircuitBreaker;
bool circuit_breaker_init(CircuitBreaker *breaker,unsigned failure_threshold,uint64_t cooldown_ms);
bool circuit_breaker_allow(CircuitBreaker *breaker,uint64_t now_ms);
void circuit_breaker_success(CircuitBreaker *breaker);
void circuit_breaker_failure(CircuitBreaker *breaker,uint64_t now_ms);
#endif
