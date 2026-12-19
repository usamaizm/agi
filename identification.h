#ifndef IDENTIFICATION_H
#define IDENTIFICATION_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

typedef struct {
    int id;
    char name[64];
    int type;
    time_t created_at;
    int verified_flag;
    char metadata[128];
} IdentificationState;

void identification_init(void* state);
void identification_run(void* state);
void identification_cleanup(void* state);

/* Record an identification exactly as reported. Empty or
 * over-long names, non-positive ids, and negative types leave
 * state untouched. A recorded identification is unverified:
 * identity is not trust. */
void identification_create(IdentificationState* ids, int id,
                           const char* name, int type);
/* Explicit producer assertion only; verifies nothing that was
 * not first recorded. Message handlers never call this. */
void identification_verify(IdentificationState* ids);
int identification_is_verified(IdentificationState* ids);
void identification_get_name(IdentificationState* ids, char* out,
                             int max);

/* Binary MSG_NOTIFY payload for identification_handle_message
 * and identifications_handle_message. */
typedef struct {
    int id;                 /* > 0 */
    int type;               /* >= 0, as reported */
    int64_t created_at;     /* >= 0, producer-reported seconds */
    char name[64];          /* nonempty, zero-padded */
    char metadata[128];     /* zero-padded, may be empty */
} IdentificationMsg;

/* Real handler (dummy-handler tranche 9): MSG_NOTIFY
 * IdentificationMsg records the identification exactly and
 * unverified. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int identification_handle_message(const Message* msg);

IdentificationState* identification_module_state(void);
Module* identification_module(void);

#endif
