#ifndef HEALTH_MONITOR_H
#define HEALTH_MONITOR_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define HEALTH_MONITOR_MAX_COMPONENTS 64
#define HEALTH_MONITOR_NAME 48
typedef enum { HEALTH_UNKNOWN=0, HEALTHY, HEALTH_DEGRADED, HEALTH_STALE, HEALTH_FAILED } HealthStatus;
typedef struct { char name[HEALTH_MONITOR_NAME]; uint64_t last_heartbeat_ms; uint64_t timeout_ms; HealthStatus status; bool observed; } HealthComponent;
typedef struct { HealthComponent components[HEALTH_MONITOR_MAX_COMPONENTS]; size_t count; } HealthMonitor;
void health_monitor_init(HealthMonitor *monitor);
int health_monitor_register(HealthMonitor *monitor,const char *name,uint64_t timeout_ms);
bool health_monitor_heartbeat(HealthMonitor *monitor,const char *name,uint64_t now_ms);
bool health_monitor_set_status(HealthMonitor *monitor,const char *name,HealthStatus status);
size_t health_monitor_evaluate(HealthMonitor *monitor,uint64_t now_ms);
const HealthComponent *health_monitor_get(const HealthMonitor *monitor,const char *name);
#endif
