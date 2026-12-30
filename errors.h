#ifndef ERRORS_H
#define ERRORS_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>
#include <stdbool.h>

#define MAX_ERROR_LOG 64
#define ERR_MSG_SIZE 128

typedef struct {
    char message[ERR_MSG_SIZE];
    int code;
    time_t timestamp;
} ErrorEntry;

typedef struct {
    ErrorEntry errors[MAX_ERROR_LOG];
    int count;
    int head;
} ErrorsState;

void errors_init(void* state);
void errors_run(void* state);
void errors_cleanup(void* state);

/* Log appends exactly or not at all: invalid input and a
 * full log are no-ops, never truncation or silent eviction,
 * so count is the exact number logged since clear. Codes
 * are agi_status values (error.h), AGI_OK excluded. */
void errors_log(ErrorsState* es, int code, const char* msg);
const ErrorEntry* errors_get(ErrorsState* es, int index);
int errors_count(ErrorsState* es);
void errors_clear(ErrorsState* es);

/* Binary MSG_NOTIFY payload for errors_handle_message. */
typedef struct {
    char message[ERR_MSG_SIZE]; /* zero-padded, non-empty */
    int32_t code;      /* agi_status, AGI_ERR_INVALID..AGI_ERR_STATE */
    int64_t timestamp; /* >= 0, producer-reported seconds */
} ErrorsLogMsg;

/* Real handler (dummy-handler tranche 15): MSG_NOTIFY
 * ErrorsLogMsg appends one producer-reported error exactly;
 * a full log rejects instead of evicting the oldest entry.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
#define ERRORS_CMD_MAGIC 0x45525253u
typedef enum { ERRORS_CMD_LOG=1, ERRORS_CMD_CLEAR=2, ERRORS_CMD_QUERY=3 } ErrorsCmdOp;
typedef struct { uint32_t magic; int32_t op; char message[ERR_MSG_SIZE]; int32_t code; } ErrorsCmdMsg;
/* Tranche 6: MSG_REQUEST log/clear/query bounded history (distinct from error slot). */
int errors_handle_message(const Message* msg);

ErrorsState* errors_module_state(void);
Module* errors_module(void);

#endif
