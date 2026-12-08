#ifndef DECRYPT_H
#define DECRYPT_H

#include "module.h"
#include <stddef.h>

#define MAX_KEY_LENGTH 64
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

void decrypt_set_key(DecryptState* d, const char* key);
int decrypt_data(DecryptState* d, const char* input, char* output, int output_size);
char decrypt_char(DecryptState* d, char c, size_t position);
float decrypt_get_success_rate(DecryptState* d);

DecryptState* decrypt_module_state(void);
Module* decrypt_module(void);

#endif
