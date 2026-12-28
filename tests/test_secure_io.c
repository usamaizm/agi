/* test_secure_io.c -- lane BF security hardening.
 *
 * Covers: agi_ct_equal (equal, first/last-byte difference,
 * NULL fail-closed, zero length), agi_secure_wipe,
 * agi_open_private_temp (exclusive owner-only creation, stale
 * temp replacement, planted-symlink target untouched on
 * POSIX), and the learning_load hardening that rides on it:
 * a header declaring a payload over the bound is rejected
 * before allocation, and trailing bytes after the declared
 * payload reject, both with live state untouched; the same
 * bound and trailing-byte rules cover
 * learning_snapshot_verify_digest. A normal
 * save/load round-trip still succeeds, and a planted symlink
 * at "<path>.tmp" does not redirect a learning_save.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "curiosity.h"
#include "learning.h"
#include "learning_persistence.h"
#include "metacognition.h"
#include "secure_io.h"

static void put_u32(unsigned char* p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
    p[2] = (unsigned char)((v >> 16) & 0xffu);
    p[3] = (unsigned char)((v >> 24) & 0xffu);
}

static long read_all(const char* path, unsigned char* buf, long cap)
{
    FILE* f = fopen(path, "rb");
    assert(f != NULL);
    long n = (long)fread(buf, 1, (size_t)cap, f);
    assert(fclose(f) == 0);
    return n;
}

int main(void)
{
    /* --- constant-time equality semantics --- */
    const unsigned char a[32] = {1, 2, 3};
    unsigned char b[32] = {1, 2, 3};
    assert(agi_ct_equal(a, b, sizeof(a)) == 1);
    b[0] ^= 0xff;
    assert(agi_ct_equal(a, b, sizeof(a)) == 0);
    b[0] ^= 0xff;
    b[31] ^= 0x01;
    assert(agi_ct_equal(a, b, sizeof(a)) == 0);
    assert(agi_ct_equal(NULL, b, sizeof(a)) == 0);
    assert(agi_ct_equal(a, NULL, sizeof(a)) == 0);
    assert(agi_ct_equal(NULL, NULL, 0) == 1);
    printf("A: agi_ct_equal semantics\n");

    /* --- secure wipe --- */
    unsigned char secret[16];
    memset(secret, 0xa5, sizeof(secret));
    agi_secure_wipe(secret, sizeof(secret));
    for (size_t i = 0; i < sizeof(secret); i++) assert(secret[i] == 0);
    agi_secure_wipe(NULL, 16); /* no-op, must not crash */
    printf("B: agi_secure_wipe\n");

    /* --- private temp creation --- */
    remove("secure-io-test.tmp");
    FILE* f = agi_open_private_temp("secure-io-test.tmp");
    assert(f != NULL);
    assert(fwrite("data", 1, 4, f) == 4);
    assert(fclose(f) == 0);
#ifndef _WIN32
    struct stat st;
    assert(stat("secure-io-test.tmp", &st) == 0);
    assert((st.st_mode & 0777) == 0600);
#endif
    /* Stale temp from a crashed save is replaced, not fatal. */
    f = agi_open_private_temp("secure-io-test.tmp");
    assert(f != NULL);
    assert(fwrite("new", 1, 3, f) == 3);
    assert(fclose(f) == 0);
    unsigned char buf[64];
    assert(read_all("secure-io-test.tmp", buf, sizeof(buf)) == 3);
    assert(memcmp(buf, "new", 3) == 0);
    remove("secure-io-test.tmp");
    assert(agi_open_private_temp(NULL) == NULL);
    assert(agi_open_private_temp("") == NULL);
    printf("C: agi_open_private_temp exclusive + stale replace\n");

#ifndef _WIN32
    /* --- planted symlink at the temp name is not followed --- */
    remove("secure-io-victim.txt");
    remove("secure-io-link.tmp");
    f = fopen("secure-io-victim.txt", "wb");
    assert(f != NULL);
    assert(fwrite("victim", 1, 6, f) == 6);
    assert(fclose(f) == 0);
    assert(symlink("secure-io-victim.txt", "secure-io-link.tmp") == 0);
    f = agi_open_private_temp("secure-io-link.tmp");
    assert(f != NULL);
    assert(fwrite("payload", 1, 7, f) == 7);
    assert(fclose(f) == 0);
    /* Victim untouched; the temp name is now a regular file. */
    assert(read_all("secure-io-victim.txt", buf, sizeof(buf)) == 6);
    assert(memcmp(buf, "victim", 6) == 0);
    struct stat lst;
    assert(lstat("secure-io-link.tmp", &lst) == 0);
    assert(S_ISREG(lst.st_mode));
    assert((lst.st_mode & 0777) == 0600);
    assert(read_all("secure-io-link.tmp", buf, sizeof(buf)) == 7);
    assert(memcmp(buf, "payload", 7) == 0);
    remove("secure-io-victim.txt");
    remove("secure-io-link.tmp");
    printf("D: planted symlink not followed, target untouched\n");
#endif

    /* --- learning persistence hardening --- */
    static LearningState state;
    static curiosity_state curiosity;
    static MetacognitionState meta;
    memset(&state, 0, sizeof(state));
    memset(&curiosity, 0, sizeof(curiosity));
    memset(&meta, 0, sizeof(meta));
    learning_init(&state);
    assert(learning_acquire_skill(&state, "wet") == 0);
    meta.predictions_observed = 7;

#ifndef _WIN32
    /* Symlink planted at the save temp name must not redirect
     * the snapshot write. */
    remove("secure-io-save.dat");
    remove("secure-io-save.dat.tmp");
    remove("secure-io-save-victim.txt");
    f = fopen("secure-io-save-victim.txt", "wb");
    assert(f != NULL);
    assert(fwrite("victim", 1, 6, f) == 6);
    assert(fclose(f) == 0);
    assert(symlink("secure-io-save-victim.txt",
                   "secure-io-save.dat.tmp") == 0);
#endif
    assert(learning_save(&state, &curiosity, &meta,
                         "secure-io-save.dat") == 0);
#ifndef _WIN32
    assert(read_all("secure-io-save-victim.txt", buf, sizeof(buf)) == 6);
    assert(memcmp(buf, "victim", 6) == 0);
    assert(stat("secure-io-save.dat", &st) == 0);
    assert((st.st_mode & 0777) == 0600);
    remove("secure-io-save-victim.txt");
#endif
    /* Round-trip still loads. */
    meta.predictions_observed = 99;
    assert(learning_load(&state, &curiosity, &meta,
                         "secure-io-save.dat") == 0);
    assert(meta.predictions_observed == 7);
    assert(state.skill_count == 1);
    assert(learning_snapshot_verify_digest("secure-io-save.dat") == 0);
    printf("E: learning_save private temp + round-trip\n");

    /* Header declaring an over-bound payload rejects before
     * allocation, live state untouched. */
    static unsigned char file_buf[16384];
    long len = read_all("secure-io-save.dat", file_buf,
                        sizeof(file_buf));
    assert(len > 19);
    put_u32(file_buf + 11, 0xffffffffu);
    f = fopen("secure-io-save.dat", "wb");
    assert(f != NULL);
    assert(fwrite(file_buf, 1, (size_t)len, f) == (size_t)len);
    assert(fclose(f) == 0);
    meta.predictions_observed = 42;
    assert(learning_load(&state, &curiosity, &meta,
                         "secure-io-save.dat") == -1);
    assert(learning_snapshot_verify_digest("secure-io-save.dat") == -1);
    assert(meta.predictions_observed == 42);
    assert(state.skill_count == 1);
    printf("F: over-bound payload_len rejected, state untouched\n");

    /* Trailing bytes after the declared payload reject. */
    assert(learning_save(&state, &curiosity, &meta,
                         "secure-io-save.dat") == 0);
    f = fopen("secure-io-save.dat", "ab");
    assert(f != NULL);
    assert(fputc(0xee, f) == 0xee);
    assert(fclose(f) == 0);
    meta.predictions_observed = 42;
    assert(learning_load(&state, &curiosity, &meta,
                         "secure-io-save.dat") == -1);
    assert(meta.predictions_observed == 42);
    assert(state.skill_count == 1);
    assert(learning_snapshot_verify_digest("secure-io-save.dat") == -1);
    remove("secure-io-save.dat");
    printf("G: trailing bytes rejected, state untouched\n");

    printf("test_secure_io: OK\n");
    return 0;
}
