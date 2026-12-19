#ifndef DECRYPT_H
#define DECRYPT_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#ifndef MAX_KEY_LENGTH
#define MAX_KEY_LENGTH 64
#endif
#define MAX_DECRYPTED_SIZE 512

typedef struct {
    char key[MAX_KEY_LENGTH];
    size_t key_length;
    int algorithm;
    long decryption_count;
    float success_rate;
    int failed_attempts;
} DecryptState;

void decrypt_init(void* state);
void decrypt_run(void* state);
void decrypt_cleanup(void* state);

/* Records the key exactly; an empty or over-long key is a
 * no-op, never truncated into a different key. */
void decrypt_set_key(DecryptState* d, const char* key);
/* Decrypts exactly, or not at all: malformed arguments
 * and input that does not fit the output reject (-1)
 * with output and counters untouched; without a key the
 * attempt is counted as failed and the output is
 * untouched, never filled with shifted plaintext.
 * success_rate is the exact counted ratio, NAN (unreported)
 * before any attempt instead of an invented 1.0. */
int decrypt_data(DecryptState* d, const char* input, char* output, int output_size);
char decrypt_char(DecryptState* d, char c, size_t position);
float decrypt_get_success_rate(DecryptState* d);

/* Binary MSG_NOTIFY payload for decrypt_handle_message:
 * producer-reported decryption state. The key itself is
 * never carried by message. */
typedef struct {
    int32_t algorithm;        /* >= 0; 0 = unreported */
    int32_t decryption_count; /* >= 0 */
    int32_t failed_attempts;  /* >= 0 */
    float success_rate;       /* exact counted ratio; NAN if none */
} DecryptReportMsg;

/* Real handler (dummy-handler tranche 17): MSG_NOTIFY
 * DecryptReportMsg records the producer-reported state
 * exactly and decrypts nothing. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int decrypt_handle_message(const Message* msg);

DecryptState* decrypt_module_state(void);
Module* decrypt_module(void);

#endif
