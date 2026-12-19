#ifndef SHA256_H
#define SHA256_H

/*
 * sha256.h -- self-contained SHA-256 (FIPS 180-4).
 *
 * No external dependency: the default build must stay offline and
 * self-contained, and OpenSSL is optional (PQC only), so the digest
 * used by the learning snapshot format is implemented in-repo.
 * This is an integrity digest, not authentication: there is no
 * key, so anyone who can rewrite a file can recompute it.
 */

#include <stddef.h>
#include <stdint.h>

#define SHA256_DIGEST_LEN 32u
#define SHA256_BLOCK_LEN 64u

typedef struct {
    uint32_t state[8];
    uint64_t total_len;
    unsigned char block[SHA256_BLOCK_LEN];
    size_t block_len;
} Sha256Ctx;

void sha256_init(Sha256Ctx* ctx);
void sha256_update(Sha256Ctx* ctx, const unsigned char* data, size_t len);
void sha256_final(Sha256Ctx* ctx, unsigned char out[SHA256_DIGEST_LEN]);

/* One-shot convenience wrapper. data may be NULL only when len == 0. */
void sha256(const unsigned char* data, size_t len,
            unsigned char out[SHA256_DIGEST_LEN]);

#endif
