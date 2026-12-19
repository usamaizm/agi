#ifndef RECEIVE_H
#define RECEIVE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define RECEIVE_QUEUE_MAX 64
#define RECEIVE_PORT_MAX 32
/* Message-bounded entry data; longer entries (to 255) via
 * receive_push. */
#define RECEIVE_REPORT_DATA_MAX 200

typedef struct {
    int type;
    char port[RECEIVE_PORT_MAX];
    char data[256];
    int size;
} ReceiveEntry;

typedef struct {
    ReceiveEntry queue[RECEIVE_QUEUE_MAX];
    int queue_head;
    int queue_tail;
    int queue_size;
    int recv_count;
    int last_recv_type;
    int bytes_received;
} ReceiveState;

void receive_init(void* state);
void receive_run(void* state);
void receive_cleanup(void* state);

/* Poll consumes the first matching entry only when it fits
 * whole in out_data (plus a NUL for type 3); a too-small
 * buffer rejects (-1) with the entry still queued. */
int receive_poll(ReceiveState* rs, const char* port, int* out_type, void* out_data, int max_size);
int receive_peek(ReceiveState* rs, const char* port);
/* Push records an entry exactly: port nonempty and never
 * truncated, size 0..255, data never truncated. */
int receive_push(ReceiveState* rs, const char* port, int type, const void* data, int size);

int receive_int(ReceiveState* rs, const char* port, int* out_val);
int receive_float(ReceiveState* rs, const char* port, float* out_val);
int receive_str(ReceiveState* rs, const char* port, char* out_str, int max_size);

/* Binary MSG_NOTIFY payload: one producer-reported entry,
 * appended exactly; nothing is received by message beyond
 * the report. Type nonzero, port nonempty zero-padded,
 * size 0..RECEIVE_REPORT_DATA_MAX with zero padding past
 * size. Poll counters are untouched. */
typedef struct {
    int32_t type;
    int32_t size;
    char port[RECEIVE_PORT_MAX]; /* zero-padded */
    char data[RECEIVE_REPORT_DATA_MAX];
} ReceiveReportMsg;

/* Real handler (dummy-handler tranche 32): MSG_NOTIFY
 * ReceiveReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int receive_handle_message(const Message* msg);

ReceiveState* receive_module_state(void);
Module* receive_module(void);

#endif
