#include "decrypt.h"
#include "memory_safety.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static DecryptState decrypt_state = {0};

static void decrypt_update_rate(DecryptState* d) {
    long total = d->decryption_count + d->failed_attempts;
    d->success_rate = total > 0
        ? (float)d->decryption_count / (float)total
        : NAN;
}

void decrypt_init(void* state) {
    DecryptState* d = (DecryptState*)state;
    if (!d) return;
    /* No key, algorithm, count, or success rate is
     * invented; the rate is unreported (NAN) until an
     * attempt is actually counted. */
    memset(d, 0, sizeof(*d));
    d->success_rate = NAN;
}

void decrypt_set_key(DecryptState* d, const char* key) {
    if (!d || !key || key[0] == '\0' ||
        strlen(key) >= MAX_KEY_LENGTH) {
        return;
    }
    safe_strcpy(d->key, key, sizeof(d->key));
    d->key_length = strlen(key);
}

char decrypt_char(DecryptState* d, char c, size_t position) {
    if (!d || d->key_length == 0 ||
        d->key_length >= MAX_KEY_LENGTH) {
        return c;
    }
    int key_char = (unsigned char)d->key[position % d->key_length];
    int shift = (key_char + (int)(position % 256U)) % 256;
    return (char)(((unsigned char)c - shift + 256) % 256);
}

int decrypt_data(DecryptState* d, const char* input, char* output,
                 int output_size) {
    if (!d || !input || !output || output_size <= 0 ||
        strlen(input) >= (size_t)output_size ||
        d->decryption_count < 0 || d->failed_attempts < 0) {
        return -1;
    }
    if (d->key_length == 0 || d->key_length >= MAX_KEY_LENGTH) {
        if (d->failed_attempts == INT_MAX) return -1;
        d->failed_attempts++;
        decrypt_update_rate(d);
        return -1;
    }
    if (d->decryption_count == LONG_MAX) return -1;
    size_t input_len = strlen(input);
    for (size_t i = 0; i < input_len; i++) {
        output[i] = decrypt_char(d, input[i], i);
    }
    output[input_len] = '\0';
    d->decryption_count++;
    decrypt_update_rate(d);
    return 0;
}

float decrypt_get_success_rate(DecryptState* d) {
    return d ? d->success_rate : NAN;
}

int decrypt_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(DecryptReportMsg)) {
        return -1;
    }
    DecryptReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    long total = (long)payload.decryption_count +
                 (long)payload.failed_attempts;
    float exact_rate = total > 0
        ? (float)payload.decryption_count / (float)total
        : NAN;
    if (payload.algorithm < 0 || payload.decryption_count < 0 ||
        payload.failed_attempts < 0 ||
        (total == 0 && !isnan(payload.success_rate)) ||
        (total > 0 && payload.success_rate != exact_rate)) {
        return -1;
    }
    decrypt_state.algorithm = (int)payload.algorithm;
    decrypt_state.decryption_count = (long)payload.decryption_count;
    decrypt_state.failed_attempts = (int)payload.failed_attempts;
    decrypt_state.success_rate = payload.success_rate;
    return 0;
}

void decrypt_run(void* state) {
    (void)state;
}

void decrypt_cleanup(void* state) {
    DecryptState* d = (DecryptState*)state;
    if (d) memset(d, 0, sizeof(*d));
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
