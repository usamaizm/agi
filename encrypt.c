#include "encrypt.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static EncryptState encrypt_state = {0};

void encrypt_init(void* state) {
    EncryptState* e = (EncryptState*)state;
    e->key_length = 0;
    e->algorithm = 1;
    e->encryption_count = 0;
    e->entropy = 0.5f;
    e->key[0] = '\0';
    printf("[Encrypt] Module initialized\n");
}

void encrypt_set_key(EncryptState* e, const char* key) {
    if (!e || !key) return;
    strncpy(e->key, key, MAX_KEY_LENGTH - 1);
    e->key[MAX_KEY_LENGTH - 1] = '\0';
    e->key_length = strlen(e->key);
    
    float key_entropy = 0.0f;
    for (size_t i = 0; i < e->key_length; i++) {
        key_entropy += (unsigned char)e->key[i];
    }
    e->entropy = (key_entropy / (e->key_length * 256.0f));
}

char encrypt_char(EncryptState* e, char c, size_t position) {
    if (!e || e->key_length == 0) return c;
    
    int key_char = (unsigned char)e->key[position % e->key_length];
    int shift = (key_char + (int)(position % 256U)) % 256;
    return (char)(((unsigned char)c + shift) % 256);
}

void encrypt_data(EncryptState* e, const char* input, char* output, int output_size) {
    if (!e || !input || !output || output_size <= 0) return;
    
    size_t input_len = strlen(input);
    if (input_len >= (size_t)output_size) {
        input_len = (size_t)output_size - 1;
    }
    
    for (size_t i = 0; i < input_len; i++) {
        output[i] = encrypt_char(e, input[i], i);
    }
    output[input_len] = '\0';
    
    e->encryption_count++;
}

float encrypt_get_entropy(EncryptState* e) {
    return e ? e->entropy : 0.0f;
}

void encrypt_run(void* state) {
    EncryptState* e = (EncryptState*)state;
    SystemContext* ctx = agi_context();
    if (!e || !ctx) return;

    if (e->encryption_count > 0) {
        emit_action(ctx, 1, 0.02f, 100);
    }
}

void encrypt_cleanup(void* state) {
    EncryptState* e = (EncryptState*)state;
    if (e) {
        printf("[Encrypt] Total encryptions: %ld\n", e->encryption_count);
        printf("[Encrypt] Key entropy: %.2f\n", e->entropy);
    }
}

EncryptState* encrypt_module_state(void) {
    return &encrypt_state;
}

Module* encrypt_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "encrypt", &encrypt_state, encrypt_init, encrypt_run, encrypt_cleanup);
    }
    return &m;
}
