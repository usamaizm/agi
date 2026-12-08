#include "decrypt.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static DecryptState decrypt_state = {0};

void decrypt_init(void* state) {
    DecryptState* d = (DecryptState*)state;
    d->key_length = 0;
    d->algorithm = 1;
    d->decryption_count = 0;
    d->success_rate = 1.0f;
    d->failed_attempts = 0;
    d->key[0] = '\0';
    printf("[Decrypt] Module initialized\n");
}

void decrypt_set_key(DecryptState* d, const char* key) {
    if (!d || !key) return;
    strncpy(d->key, key, MAX_KEY_LENGTH - 1);
    d->key[MAX_KEY_LENGTH - 1] = '\0';
    d->key_length = strlen(d->key);
}

char decrypt_char(DecryptState* d, char c, size_t position) {
    if (!d || d->key_length == 0) return c;
    
    int key_char = (unsigned char)d->key[position % d->key_length];
    int shift = (key_char + (int)(position % 256U)) % 256;
    return (char)(((unsigned char)c - shift + 256) % 256);
}

int decrypt_data(DecryptState* d, const char* input, char* output, int output_size) {
    if (!d || !input || !output || output_size <= 0) return -1;
    
    size_t input_len = strlen(input);
    if (input_len >= (size_t)output_size) {
        input_len = (size_t)output_size - 1;
    }
    
    for (size_t i = 0; i < input_len; i++) {
        output[i] = decrypt_char(d, input[i], i);
    }
    output[input_len] = '\0';
    
    if (d->key_length == 0) {
        d->failed_attempts++;
    } else {
        d->decryption_count++;
    }
    
    if (d->decryption_count + d->failed_attempts > 0) {
        d->success_rate = (float)d->decryption_count / (d->decryption_count + d->failed_attempts);
    }
    
    return d->key_length > 0 ? 0 : -1;
}

float decrypt_get_success_rate(DecryptState* d) {
    return d ? d->success_rate : 0.0f;
}

void decrypt_run(void* state) {
    DecryptState* d = (DecryptState*)state;
    SystemContext* ctx = agi_context();
    if (!d || !ctx) return;

    if (d->decryption_count > 0 && d->success_rate > 0.5f) {
        emit_action(ctx, 1, 0.02f, 101);
    }
    
    if (d->failed_attempts > 5) {
        emit_action(ctx, 2, 0.1f, 101);
    }
}

void decrypt_cleanup(void* state) {
    DecryptState* d = (DecryptState*)state;
    if (d) {
        printf("[Decrypt] Total decryptions: %ld\n", d->decryption_count);
        printf("[Decrypt] Failed attempts: %d\n", d->failed_attempts);
        printf("[Decrypt] Success rate: %.2f%%\n", d->success_rate * 100.0f);
    }
}

DecryptState* decrypt_module_state(void) {
    return &decrypt_state;
}

Module* decrypt_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "decrypt", &decrypt_state, decrypt_init, decrypt_run, decrypt_cleanup);
    }
    return &m;
}
