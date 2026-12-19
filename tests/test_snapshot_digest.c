/* test_snapshot_digest.c -- Milestone D, D4: SHA-256 snapshot digest.
 *
 * Covers: FIPS 180-4 test vectors for the in-repo SHA-256 (empty,
 * "abc", the 56-byte two-block vector, and streaming in odd-sized
 * chunks), the tag-4 digest section written by learning_save /
 * learning_snapshot_write, rejection of a payload tamper whose
 * FNV-1a header checksum was recomputed to match (so only the
 * digest can catch it) with live state untouched, rejection of a
 * corrupted digest, and legacy acceptance of a pre-digest file
 * (no tag 4, FNV-1a only).
 *
 * Scope honesty: the digest is integrity, not authentication --
 * there is no key, so a deliberate rewrite can recompute it. This
 * proves corruption/tamper detection beyond the 32-bit checksum,
 * nothing more. Automatic rollback remains unimplemented.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "curiosity.h"
#include "learning.h"
#include "learning_persistence.h"
#include "metacognition.h"
#include "sha256.h"

static LearningState state;
static curiosity_state curiosity;
static MetacognitionState meta;

static void hex(const unsigned char* digest, char* out)
{
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < 32; i++) {
        out[i * 2] = digits[digest[i] >> 4];
        out[i * 2 + 1] = digits[digest[i] & 0xf];
    }
    out[64] = '\0';
}

static void check_vector(const char* msg, const char* expected)
{
    unsigned char digest[SHA256_DIGEST_LEN];
    char got[65];
    sha256((const unsigned char*)msg, strlen(msg), digest);
    hex(digest, got);
    assert(strcmp(got, expected) == 0);
}

static uint32_t get_u32(const unsigned char* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put_u32(unsigned char* p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
    p[2] = (unsigned char)((v >> 16) & 0xffu);
    p[3] = (unsigned char)((v >> 24) & 0xffu);
}

static uint32_t fnv1a(const unsigned char* data, size_t len)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; i++) {
        h ^= data[i];
        h *= 16777619u;
    }
    return h;
}

static unsigned char* read_file(const char* path, long* len_out)
{
    FILE* f = fopen(path, "rb");
    assert(f != NULL);
    assert(fseek(f, 0, SEEK_END) == 0);
    long len = ftell(f);
    assert(len > 0);
    assert(fseek(f, 0, SEEK_SET) == 0);
    unsigned char* buf = (unsigned char*)malloc((size_t)len);
    assert(buf != NULL);
    assert(fread(buf, 1, (size_t)len, f) == (size_t)len);
    assert(fclose(f) == 0);
    *len_out = len;
    return buf;
}

static void write_file(const char* path, const unsigned char* buf, long len)
{
    FILE* f = fopen(path, "wb");
    assert(f != NULL);
    assert(fwrite(buf, 1, (size_t)len, f) == (size_t)len);
    assert(fclose(f) == 0);
}

int main(void)
{
    /* --- A: FIPS 180-4 vectors, one-shot and streaming. --- */
    check_vector("",
        "e3b0c44298fc1c149afbf4c8996fb924"
        "27ae41e4649b934ca495991b7852b855");
    check_vector("abc",
        "ba7816bf8f01cfea414140de5dae2223"
        "b00361a396177a9cb410ff61f20015ad");
    check_vector("abcdbcdecdefdefgefghfghighijhijk"
                 "ijkljklmklmnlmnomnopnopq",
        "248d6a61d20638b8e5c026930c3e6039"
        "a33ce45964ff2167f6ecedd419db06c1");
    {
        /* Streaming in odd chunks matches the one-shot digest. */
        const char* msg = "abcdbcdecdefdefgefghfghighijhijk"
                          "ijkljklmklmnlmnomnopnopq";
        Sha256Ctx ctx;
        unsigned char digest[SHA256_DIGEST_LEN];
        char got[65];
        sha256_init(&ctx);
        sha256_update(&ctx, (const unsigned char*)msg, 1);
        sha256_update(&ctx, (const unsigned char*)msg + 1, 55);
        sha256_final(&ctx, digest);
        hex(digest, got);
        assert(strcmp(got,
            "248d6a61d20638b8e5c026930c3e6039"
            "a33ce45964ff2167f6ecedd419db06c1") == 0);
        printf("A: SHA-256 FIPS vectors + streaming\n");
    }

    /* --- B: written snapshot carries a correct final tag 4. --- */
    memset(&state, 0, sizeof(state));
    memset(&curiosity, 0, sizeof(curiosity));
    memset(&meta, 0, sizeof(meta));
    learning_init(&state);
    assert(learning_acquire_skill(&state, "wet") == 0);
    meta.predictions_observed = 7;
    assert(learning_snapshot_write(&state, &curiosity, &meta,
                                   "digest-test.dat") == 0);
    long len = 0;
    unsigned char* buf = read_file("digest-test.dat", &len);
    assert(memcmp(buf, "AGILRN1", 7) == 0);
    uint32_t payload_len = get_u32(buf + 11);
    assert(len == 19 + (long)payload_len);
    /* Final section: tag 4, length 32, digest of all before it. */
    const unsigned char* digest_section = buf + len - 40;
    assert(get_u32(digest_section) == 4u);
    assert(get_u32(digest_section + 4) == 32u);
    unsigned char expected[SHA256_DIGEST_LEN];
    sha256(buf + 19, payload_len - 40, expected);
    assert(memcmp(digest_section + 8, expected, 32) == 0);
    printf("B: snapshot carries correct final SHA-256 section\n");

    /* --- C: payload tamper with recomputed FNV-1a still rejects.
     * Flip a skill-name byte, fix the header checksum so only the
     * digest can catch it; live state must be untouched. --- */
    buf[19 + 8 + 8] ^= 0xff; /* inside tag-1 payload */
    put_u32(buf + 15, fnv1a(buf + 19, payload_len));
    write_file("digest-test.dat", buf, len);
    assert(learning_snapshot_read(&state, &curiosity, &meta,
                                  "digest-test.dat") == -1);
    assert(state.skill_count == 1);
    assert(strcmp(state.skills[0].name, "wet") == 0);
    assert(meta.predictions_observed == 7);
    printf("C: tamper with fixed FNV-1a rejected by digest\n");

    /* --- D: corrupted digest itself rejects. --- */
    assert(learning_snapshot_write(&state, &curiosity, &meta,
                                   "digest-test.dat") == 0);
    free(buf);
    buf = read_file("digest-test.dat", &len);
    buf[len - 1] ^= 0xff;
    put_u32(buf + 15, fnv1a(buf + 19, payload_len));
    write_file("digest-test.dat", buf, len);
    assert(learning_snapshot_read(&state, &curiosity, &meta,
                                  "digest-test.dat") == -1);
    assert(state.skill_count == 1);
    printf("D: corrupted digest rejected, state untouched\n");

    /* --- E: legacy pre-digest file (tag 4 stripped, header fixed)
     * still loads, FNV-1a only. --- */
    assert(learning_snapshot_write(&state, &curiosity, &meta,
                                   "digest-test.dat") == 0);
    free(buf);
    buf = read_file("digest-test.dat", &len);
    long legacy_len = len - 40;
    put_u32(buf + 11, payload_len - 40);
    put_u32(buf + 15, fnv1a(buf + 19, payload_len - 40));
    write_file("digest-test.dat", buf, legacy_len);
    meta.predictions_observed = 99;
    assert(learning_snapshot_read(&state, &curiosity, &meta,
                                  "digest-test.dat") == 0);
    assert(meta.predictions_observed == 7);
    assert(strcmp(state.skills[0].name, "wet") == 0);
    printf("E: legacy digest-less snapshot still loads\n");

    free(buf);
    remove("digest-test.dat");
    printf("test_snapshot_digest: all passed\n");
    return 0;
}
