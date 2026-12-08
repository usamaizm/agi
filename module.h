#ifndef MODULE_H
#define MODULE_H

/*
 * module.h — the Module contract every registered module fills.
 *
 * A module is: a name, a state pointer, init/run/cleanup
 * callbacks, and (via the kernel) a handle_message. run is the
 * run_autonomous signature the loop sweeps. Modules that cannot
 * say what signals they consume, at what threshold they fire,
 * and what they emit are not done (docs/NERVOUS_SYSTEM.md §10).
 */

#include <stdbool.h>
#include <stdint.h>

#define MODULE_NAME_MAX 32
#define MAX_ACTIONS 64

#define ACTION_REWARD 1
#define ACTION_PENALTY 2
#define ACTION_LOAD_PLUGIN 3
#define ACTION_UNLOAD_PLUGIN 4

typedef struct {
    int type;
    float value;
    int module_id;
} Action;

typedef struct {
    int tick;
    float score;
    Action actions[MAX_ACTIONS];
    int action_count;
} SystemContext;

typedef void (*ModuleInit)(void*);
typedef void (*ModuleRun)(void*);
typedef void (*ModuleCleanup)(void*);
typedef bool (*ModuleCheck)(void*);

typedef struct {
    char name[MODULE_NAME_MAX];
    void* state;
    ModuleInit init;
    ModuleRun run;
    ModuleCleanup cleanup;
    float weight;
    float contribution;
    bool active;
    ModuleCheck has_work;
    int64_t last_run_us;
    int skip_count;
} Module;

void emit_action(SystemContext* ctx, int type, float value, int module_id);
void clear_actions(SystemContext* ctx);
float evaluate_actions(SystemContext* ctx);

void module_create(Module* m, const char* name, void* state, ModuleInit init, ModuleRun run, ModuleCleanup cleanup);
void module_init(Module* m);
void module_run(Module* m);
void module_cleanup(Module* m);

SystemContext* agi_context(void);

#endif
