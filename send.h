#ifndef SEND_H
#define SEND_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int sent_count;
    int last_sent_type;
    int bytes_sent;
    int error_count;
} SendState;

void send_init(void* state);
void send_run(void* state);
void send_cleanup(void* state);

/* No send transport exists: every send is refused (-1) with
 * state untouched, rather than claiming a message was sent
 * to a port that was never looked up. */
int send_message(SendState* ss, const char* port, int type, void* data, int size);

int send_int_impl(SendState* ss, const char* port, int val);
int send_float_impl(SendState* ss, const char* port, float val);
int send_str_impl(SendState* ss, const char* port, char* str);

#define send_int(ss, port, val) send_int_impl(ss, port, val)
#define send_float(ss, port, val) send_float_impl(ss, port, val)
#define send_str(ss, port, str) send_str_impl(ss, port, str)

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is sent by message. Counts and
 * bytes >= 0; with nothing sent, bytes_sent and
 * last_sent_type are 0, and a reported send carries a
 * nonzero last_sent_type. */
typedef struct {
    int32_t sent_count;
    int32_t last_sent_type;
    int32_t bytes_sent;
    int32_t error_count;
} SendReportMsg;

/* Real handler (dummy-handler tranche 32): MSG_NOTIFY
 * SendReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int send_handle_message(const Message* msg);

SendState* send_module_state(void);
Module* send_module(void);

#endif
