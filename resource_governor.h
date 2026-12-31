#ifndef RESOURCE_GOVERNOR_H
#define RESOURCE_GOVERNOR_H

/*
 * resource_governor.h — global resource ceilings, per-module
 * quotas, pressure, and admission (docs/RESOURCE_GOVERNOR.md).
 *
 * Layering: resource_budget owns per-module tick/message/
 * mutation quotas for one cycle; the governor adds the global
 * ceiling above them plus a live byte dimension, and decides
 * admission under pressure. A consume must fit BOTH the module
 * quota and the global ceiling or nothing is consumed
 * (fail-closed, denial counted). A module with no quota set is
 * denied: no quota means no admission, never unlimited.
 *
 * Byte charge is live (charged on allocation, released on
 * free); tick/message/mutation use is per cycle and reset by
 * resource_governor_run(). Ceilings of 0 deny everything in
 * that dimension; init installs finite defaults so a fresh
 * governor is bounded, not open.
 */

#include "module.h"
#include "port.h"
#include "resource_budget.h"
#include <stdint.h>

typedef enum {
    RESOURCE_GOVERNOR_TICK = 0,
    RESOURCE_GOVERNOR_MESSAGE,
    RESOURCE_GOVERNOR_MUTATION,
    RESOURCE_GOVERNOR_BYTE,
    RESOURCE_GOVERNOR_KIND_COUNT
} ResourceGovernorKind;

typedef enum {
    RESOURCE_GOVERNOR_PRESSURE_NORMAL = 0,   /* < 700 per mille */
    RESOURCE_GOVERNOR_PRESSURE_WARN,         /* >= 700 */
    RESOURCE_GOVERNOR_PRESSURE_CRITICAL,     /* >= 900 */
    RESOURCE_GOVERNOR_PRESSURE_EXHAUSTED     /* >= 1000 */
} ResourceGovernorPressure;

typedef enum {
    RESOURCE_GOVERNOR_PRIORITY_LOW = 0,
    RESOURCE_GOVERNOR_PRIORITY_NORMAL,
    RESOURCE_GOVERNOR_PRIORITY_HIGH,
    RESOURCE_GOVERNOR_PRIORITY_CRITICAL
} ResourceGovernorPriority;

/* Ceilings are capped so pressure arithmetic cannot overflow. */
#define RESOURCE_GOVERNOR_MAX_CEILING 1000000000000000ULL

#define RESOURCE_GOVERNOR_DEFAULT_TICK_CEILING 100000ULL
#define RESOURCE_GOVERNOR_DEFAULT_MESSAGE_CEILING 100000ULL
#define RESOURCE_GOVERNOR_DEFAULT_MUTATION_CEILING 10000ULL
#define RESOURCE_GOVERNOR_DEFAULT_BYTE_CEILING (64ULL * 1024ULL * 1024ULL)

typedef struct {
    ResourceBudgetState budgets;
    uint64_t ceiling[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t used[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t admitted[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t denied[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t cycles;
    int initialized;
} ResourceGovernorState;

typedef struct {
    uint64_t ceiling[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t used[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t admitted[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t denied[RESOURCE_GOVERNOR_KIND_COUNT];
    uint64_t cycles;
    unsigned pressure_per_mille;
    ResourceGovernorPressure pressure;
    int module_quotas;
} ResourceGovernorSnapshot;

void resource_governor_init(void* state);
void resource_governor_run(void* state);
void resource_governor_cleanup(void* state);

/* Set one global ceiling exactly. 0 denies the dimension.
 * Lowering below current use is allowed; further consumption
 * is denied until use falls (release or cycle reset). */
int resource_governor_set_ceiling(ResourceGovernorState* state,
                                  ResourceGovernorKind kind,
                                  uint64_t ceiling);

/* Per-module quota for one cycle, delegated to resource_budget
 * (name must fit whole, budgets >= 0; 0 denies that module). */
int resource_governor_set_module_quota(ResourceGovernorState* state,
                                       const char* module_name,
                                       int ticks, int messages,
                                       int mutations);

/* Consume amount (> 0) of a tick/message/mutation for a module.
 * Fits both quota and ceiling, or nothing is consumed and the
 * denial is counted. Byte kind is rejected here; bytes are
 * charged/released below because they are live, not per cycle. */
int resource_governor_consume(ResourceGovernorState* state,
                              const char* module_name,
                              ResourceGovernorKind kind,
                              uint64_t amount);

/* Live byte accounting (checked_allocation charges here). */
int resource_governor_charge_bytes(ResourceGovernorState* state,
                                   uint64_t amount);
int resource_governor_release_bytes(ResourceGovernorState* state,
                                    uint64_t amount);

/* Worst-dimension use as per mille of ceiling (0..1000). A
 * zero ceiling counts as exhausted, not as no pressure. */
unsigned resource_governor_pressure_per_mille(
    const ResourceGovernorState* state);
ResourceGovernorPressure resource_governor_pressure(
    const ResourceGovernorState* state);

/* Admission under pressure: normal/warn admit every priority,
 * critical admits high and above, exhausted admits nothing.
 * Invalid state or priority denies. */
int resource_governor_admit(const ResourceGovernorState* state,
                            ResourceGovernorPriority priority);

int resource_governor_snapshot(const ResourceGovernorState* state,
                               ResourceGovernorSnapshot* out);

/* Binary MSG_REQUEST command payload. Local origin only;
 * remote or malformed commands reject with state untouched.
 * Fields not used by a command must be zero. */
#define RESOURCE_GOVERNOR_COMMAND_MAGIC 0x52474f56u /* "RGOV" */

typedef enum {
    RESOURCE_GOVERNOR_COMMAND_SET_CEILING = 1,
    RESOURCE_GOVERNOR_COMMAND_SET_MODULE_QUOTA,
    RESOURCE_GOVERNOR_COMMAND_CONSUME,
    RESOURCE_GOVERNOR_COMMAND_CHARGE_BYTES,
    RESOURCE_GOVERNOR_COMMAND_RELEASE_BYTES,
    RESOURCE_GOVERNOR_COMMAND_RESET_CYCLE,
    RESOURCE_GOVERNOR_COMMAND_ADMIT
} ResourceGovernorCommand;

typedef struct {
    uint32_t magic;
    uint32_t command;
    uint32_t kind;
    uint32_t priority;
    uint64_t amount;  /* ceiling / ticks / consume / bytes */
    uint64_t amount2; /* quota messages */
    uint64_t amount3; /* quota mutations */
    char module_name[32]; /* zero-padded; empty when unused */
} ResourceGovernorCommandMsg;

int resource_governor_handle_message(const Message* msg);

ResourceGovernorState* resource_governor_module_state(void);
Module* resource_governor_module(void);

#endif
