#ifndef ENCRYPT_H
#define ENCRYPT_H

#include "module.h"
#include <stddef.h>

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

void encrypt_set_key(EncryptState* e, const char* key);
void encrypt_data(EncryptState* e, const char* input, char* output, int output_size);
char encrypt_char(EncryptState* e, char c, size_t position);
float encrypt_get_entropy(EncryptState* e);

EncryptState* encrypt_module_state(void);
Module* encrypt_module(void);

#endif
