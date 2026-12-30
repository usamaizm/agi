#ifndef IDENTITY_H
#define IDENTITY_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_SELF_MODEL 32

typedef struct {
    float reward_prob;
    float reward_amount;
    float penalty_amount;
    char self_model[MAX_SELF_MODEL][64];
    int model_count;
    time_t last_reflection;
    float self_awareness;
} IdentityState;

/* Init seeds the declared self-model and the neutral
 * reward/self_awareness (0.5) values emotion and heart
 * read, exactly; cleanup resets via init. Reflect stamps
 * the real reflection time only: it derives no awareness
 * and adds no self-model entries from other modules. */
void identity_init(void* state);
void identity_reflect(IdentityState* s);
void identity_run(void* state);
void identity_cleanup(void* state);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * self-model entry exactly (empty entry = totals-only
 * assertion). model_count must name the count after the
 * append; reward fields, self_awareness, and
 * last_reflection must match current state exactly — a
 * report claiming different awareness rejects untouched.
 * Nothing reflects by message. */
typedef struct {
    char entry[64];
    int32_t model_count;
    float reward_prob;
    float reward_amount;
    float penalty_amount;
    float self_awareness;
    int64_t last_reflection;
} IdentityReportMsg;

/* Real handler (dummy-handler tranche 42): MSG_NOTIFY
 * IdentityReportMsg appends the producer-reported entry.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
#define IDENTITY_CMD_MAGIC 0x49444531u
typedef enum { IDENTITY_CMD_REFLECT=1, IDENTITY_CMD_ADD_ENTRY=2,
               IDENTITY_CMD_QUERY_ENTRY=3 } IdentityCmdOp;
typedef struct { uint32_t magic; int32_t op; char entry[64]; } IdentityCmdMsg;
/* Tranche 9: MSG_REQUEST reflect / add-entry (duplicate or full
 * rejects; awareness untouched) / query-entry (0 iff present).
 * REFLECT entry must be all zero. Remote rejects. */
int identity_handle_message(const Message* msg);

Module* identity_module(void);
IdentityState* identity_module_state(void);

#endif
