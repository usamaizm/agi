#include "encrypt.h"
#include "memory_safety.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static EncryptState encrypt_state = {0};

void encrypt_init(void* state) {
    EncryptState* e = (EncryptState*)state;
    if (!e) return;
    /* No key, algorithm, count, or entropy is invented;
     * entropy is unmeasured (NAN) until reported. */
    memset(e, 0, sizeof(*e));
    e->entropy = NAN;
}

void encrypt_set_key(EncryptState* e, const char* key) {
    if (!e || !key || key[0] == '\0' ||
        strlen(key) >= MAX_KEY_LENGTH) {
        return;
    }
    safe_strcpy(e->key, key, sizeof(e->key));
    e->key_length = strlen(key);
    /* Setting a key measures no entropy. */
    e->entropy = NAN;
}

char encrypt_char(EncryptState* e, char c, size_t position) {
    if (!e || e->key_length == 0 ||
        e->key_length >= MAX_KEY_LENGTH) {
        return c;
    }
    int key_char = (unsigned char)e->key[position % e->key_length];
    int shift = (key_char + (int)(position % 256U)) % 256;
    return (char)(((unsigned char)c + shift) % 256);
}

void encrypt_data(EncryptState* e, const char* input, char* output,
                  int output_size) {
    if (!e || !input || !output || output_size <= 0 ||
        e->key_length == 0 || e->key_length >= MAX_KEY_LENGTH ||
        e->encryption_count == LONG_MAX ||
        strlen(input) >= (size_t)output_size) {
        return;
    }
    size_t input_len = strlen(input);
    for (size_t i = 0; i < input_len; i++) {
        output[i] = encrypt_char(e, input[i], i);
    }
    output[input_len] = '\0';
    e->encryption_count++;
}

float encrypt_get_entropy(EncryptState* e) {
    return e ? e->entropy : NAN;
}

int encrypt_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(EncryptReportMsg)) {
        return -1;
    }
    EncryptReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.algorithm < 0 || payload.encryption_count < 0 ||
        !isfinite(payload.entropy) || payload.entropy < 0.0f ||
        payload.entropy > 1.0f) {
        return -1;
    }
    encrypt_state.algorithm = (int)payload.algorithm;
    encrypt_state.encryption_count = (long)payload.encryption_count;
    encrypt_state.entropy = payload.entropy;
    return 0;
}

void encrypt_run(void* state) {
    (void)state;
}

void encrypt_cleanup(void* state) {
    EncryptState* e = (EncryptState*)state;
    if (e) memset(e, 0, sizeof(*e));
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
