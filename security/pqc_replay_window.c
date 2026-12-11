#include "pqc_replay_window.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <stdlib.h>
#include <string.h>
#include <time.h>

#define AGI_PQC_REPLAY_CAPACITY 1024u
#define AGI_PQC_REPLAY_PER_TENANT 64u
#define AGI_PQC_REPLAY_TTL_NS 600000000000ULL

typedef struct {
    char tenant_id[AGI_PQC_IDENTITY_ID_SIZE];
    char node_id[AGI_PQC_IDENTITY_ID_SIZE];
    char source[AGI_WIRE_ENDPOINT_ID_SIZE];
    uint64_t sequence;
    unsigned char fingerprint[32];
    uint64_t expires_ns;
} AgiPqcReplayEntry;

struct AgiPqcReplayWindow {
    CRYPTO_RWLOCK *lock;
    AgiPqcReplayEntry entries[AGI_PQC_REPLAY_CAPACITY];
};

AgiPqcReplayWindow *agi_pqc_replay_window_new(void) {
    AgiPqcReplayWindow *window =
        (AgiPqcReplayWindow *)calloc(1, sizeof(*window));
    if (!window) return NULL;
    window->lock = CRYPTO_THREAD_lock_new();
    if (!window->lock) {
        free(window);
        return NULL;
    }
    return window;
}

void agi_pqc_replay_window_free(AgiPqcReplayWindow *window) {
    if (!window) return;
    if (window->lock) CRYPTO_THREAD_lock_free(window->lock);
    OPENSSL_cleanse(window->entries, sizeof(window->entries));
    free(window);
}

static int peer_source_authorized(const AgiPqcPeerIdentity *peer,
                                  const char *source) {
    size_t i;
    if (!peer || !source || !source[0] ||
        !memchr(source, '\\0', AGI_WIRE_ENDPOINT_ID_SIZE) ||
        peer->endpoint_count == 0 ||
        peer->endpoint_count > AGI_PQC_IDENTITY_MAX_ENDPOINTS)
        return 0;
    for (i = 0; i < peer->endpoint_count; ++i) {
        if (!memchr(peer->endpoint_ids[i], '\\0',
                    sizeof(peer->endpoint_ids[i])))
            return 0;
        if (strcmp(peer->endpoint_ids[i], source) == 0) return 1;
    }
    return 0;
}

agi_status agi_pqc_replay_window_check_and_record(
    AgiPqcReplayWindow *window, const AgiPqcPeerIdentity *peer,
    const AgiWireMessage *message, const unsigned char *encoded,
    size_t encoded_size) {
    unsigned char fingerprint[EVP_MAX_MD_SIZE];
    unsigned int fingerprint_size = 0;
    struct timespec now;
    uint64_t now_ns, expires_ns;
    unsigned int i, free_slot = AGI_PQC_REPLAY_CAPACITY;
    unsigned int tenant_entries = 0;

    if (!window || !peer || !message || !encoded || encoded_size == 0 ||
        encoded_size > AGI_WIRE_MAX_DATAGRAM ||
        !memchr(peer->tenant_id, '\\0', sizeof(peer->tenant_id)) ||
        !memchr(peer->node_id, '\\0', sizeof(peer->node_id)) ||
        !peer->tenant_id[0] || !peer->node_id[0] ||
        message->sequence == 0 ||
        !peer_source_authorized(peer, message->source))
        return AGI_ERR_INVALID;
    if (EVP_Digest(encoded, encoded_size, fingerprint, &fingerprint_size,
                   EVP_sha256(), NULL) != 1 ||
        fingerprint_size != 32u ||
        clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
        return AGI_ERR_STATE;
    }
    now_ns = (uint64_t)now.tv_sec * 1000000000ULL +
             (uint64_t)now.tv_nsec;
    if (now_ns > UINT64_MAX - AGI_PQC_REPLAY_TTL_NS) {
        OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
        return AGI_ERR_STATE;
    }
    expires_ns = now_ns + AGI_PQC_REPLAY_TTL_NS;
    if (!CRYPTO_THREAD_write_lock(window->lock)) {
        OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
        return AGI_ERR_STATE;
    }
    for (i = 0; i < AGI_PQC_REPLAY_CAPACITY; ++i) {
        AgiPqcReplayEntry *entry = &window->entries[i];
        if (entry->expires_ns != 0 && entry->expires_ns <= now_ns)
            memset(entry, 0, sizeof(*entry));
        if (entry->expires_ns == 0) {
            if (free_slot == AGI_PQC_REPLAY_CAPACITY) free_slot = i;
            continue;
        }
        if (strcmp(entry->tenant_id, peer->tenant_id) == 0)
            ++tenant_entries;
        if (entry->sequence == message->sequence &&
            strcmp(entry->tenant_id, peer->tenant_id) == 0 &&
            strcmp(entry->node_id, peer->node_id) == 0 &&
            strcmp(entry->source, message->source) == 0) {
            agi_status result =
                CRYPTO_memcmp(entry->fingerprint, fingerprint, 32u) == 0 ?
                AGI_ERR_STATE : AGI_ERR_INVALID;
            CRYPTO_THREAD_unlock(window->lock);
            OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
            return result;
        }
    }
    if (free_slot == AGI_PQC_REPLAY_CAPACITY ||
        tenant_entries >= AGI_PQC_REPLAY_PER_TENANT) {
        CRYPTO_THREAD_unlock(window->lock);
        OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
        return AGI_ERR_FULL;
    }
    {
        AgiPqcReplayEntry *entry = &window->entries[free_slot];
        memcpy(entry->tenant_id, peer->tenant_id, strlen(peer->tenant_id) + 1);
        memcpy(entry->node_id, peer->node_id, strlen(peer->node_id) + 1);
        memcpy(entry->source, message->source, strlen(message->source) + 1);
        entry->sequence = message->sequence;
        memcpy(entry->fingerprint, fingerprint, 32u);
        entry->expires_ns = expires_ns;
    }
    CRYPTO_THREAD_unlock(window->lock);
    OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
    return AGI_OK;
}
