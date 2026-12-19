#ifndef ENCRYPT_H
#define ENCRYPT_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define MAX_KEY_LENGTH 64
#define MAX_ENCRYPTED_SIZE 512

typedef struct {
    char key[MAX_KEY_LENGTH];
    size_t key_length;
    int algorithm;
    long encryption_count;
    float entropy;
} EncryptState;

void encrypt_init(void* state);
void encrypt_run(void* state);
void encrypt_cleanup(void* state);

/* Records the key exactly; an empty or over-long key is a
 * no-op, never truncated into a different key. Entropy is
 * unmeasured (NAN) until a producer reports it: no value
 * is invented from the key bytes. */
void encrypt_set_key(EncryptState* e, const char* key);
/* Encrypts exactly, or not at all: without a key, or when
 * the input does not fit the output, output and count are
 * untouched instead of silently truncated. */
void encrypt_data(EncryptState* e, const char* input, char* output, int output_size);
char encrypt_char(EncryptState* e, char c, size_t position);
float encrypt_get_entropy(EncryptState* e);

/* Binary MSG_NOTIFY payload for encrypt_handle_message:
 * producer-reported encryption state. The key itself is
 * never carried by message. */
typedef struct {
    int32_t algorithm;        /* >= 0; 0 = unreported */
    int32_t encryption_count; /* >= 0 */
    float entropy;            /* finite, 0..1, producer-measured */
} EncryptReportMsg;

/* Real handler (dummy-handler tranche 17): MSG_NOTIFY
 * EncryptReportMsg records the producer-reported state
 * exactly and encrypts nothing. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int encrypt_handle_message(const Message* msg);

EncryptState* encrypt_module_state(void);
Module* encrypt_module(void);

#endif
