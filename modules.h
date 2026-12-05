#ifndef MODULES_H
#define MODULES_H

#include "module.h"
#include "module_registry.h"

#define MAX_MODULES 128

typedef enum {
    MOD_STATE_INIT,
    MOD_STATE_RUNNING,
    MOD_STATE_IDLE,
    MOD_STATE_ERROR,
    MOD_STATE_CLEANUP
} ModuleState;

typedef struct {
    char name[32];
    ModuleState state;
    long last_run;
    long run_count;
    float cpu_time;
    int priority;
} RegisteredModule;

typedef struct {
    RegisteredModule modules[MAX_MODULES];
    int module_count;
    char last_loaded[32];
    int auto_discovery;
} ModulesState;

void modules_init(void* state);
void modules_run(void* state);
void modules_cleanup(void* state);

int modules_register(ModulesState* m, const char* name, int priority);
int modules_unregister(ModulesState* m, const char* name);
ModuleState modules_get_state(ModulesState* m, const char* name);
void modules_list_all(ModulesState* m);

void modules_register_all(void);

ModulesState* modules_module_state(void);
Module* modules_get_module(void);

#endif