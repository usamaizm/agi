#include "rsi_build.h"

#include "os_sandbox.h"
#include "sha256.h"

#include <stdio.h>
#include <string.h>

#if !defined(_WIN32)
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static void to_hex(const unsigned char digest[SHA256_DIGEST_LEN],
                   char out_hex[RSI_BUILD_DIGEST_HEX_LEN]) {
    static const char hex[] = "0123456789abcdef";
    int i;
    for (i = 0; i < (int)SHA256_DIGEST_LEN; i++) {
        out_hex[i * 2] = hex[digest[i] >> 4];
        out_hex[i * 2 + 1] = hex[digest[i] & 0x0f];
    }
    out_hex[RSI_BUILD_DIGEST_HEX_LEN - 1] = '\0';
}

int rsi_build_digest_hex(const unsigned char* source, size_t source_len,
                         char out_hex[RSI_BUILD_DIGEST_HEX_LEN]) {
    unsigned char digest[SHA256_DIGEST_LEN];
    if (!source || !out_hex || source_len == 0 ||
        source_len > RSI_BUILD_MAX_SOURCE) {
        return -1;
    }
    sha256(source, source_len, digest);
    to_hex(digest, out_hex);
    return 0;
}

#if defined(_WIN32)

/* os_sandbox is unavailable on Windows, so the candidate build
 * fails closed before writing anything, as rsi_build.h states.
 * The digest API above stays portable. */
int rsi_build_candidate(const RsiBuildRequest* request, char* out,
                        long out_cap, RsiBuildResult* result) {
    (void)request;
    if (!result) return -1;
    memset(result, 0, sizeof(*result));
    if (out && out_cap > 0) out[0] = '\0';
    return -1;
}

#else

static int valid_hex_digest(const char* s) {
    size_t i;
    if (!s || strlen(s) != RSI_BUILD_DIGEST_HEX_LEN - 1) return 0;
    for (i = 0; i < RSI_BUILD_DIGEST_HEX_LEN - 1; i++) {
        char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0;
    }
    return 1;
}

static int constant_time_equal(const char* a, const char* b, size_t len) {
    unsigned char diff = 0;
    size_t i;
    for (i = 0; i < len; i++) {
        diff |= (unsigned char)((unsigned char)a[i] ^ (unsigned char)b[i]);
    }
    return diff == 0;
}

static int absolute_path(const char* s) {
    return s && s[0] == '/' && s[1] != '\0' &&
           strlen(s) < RSI_BUILD_PATH_MAX - 64;
}

static int write_source_exclusive(const char* path,
                                  const unsigned char* source,
                                  size_t source_len) {
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    size_t done = 0;
    if (fd < 0) return -1;
    while (done < source_len) {
        ssize_t n = write(fd, source + done, source_len - done);
        if (n <= 0) {
            close(fd);
            unlink(path);
            return -1;
        }
        done += (size_t)n;
    }
    if (fsync(fd) != 0 || close(fd) != 0) {
        unlink(path);
        return -1;
    }
    return 0;
}

static int hash_artifact(const char* path,
                         char out_hex[RSI_BUILD_DIGEST_HEX_LEN]) {
    unsigned char buf[8192];
    unsigned char digest[SHA256_DIGEST_LEN];
    Sha256Ctx ctx;
    long total = 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    sha256_init(&ctx);
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n < 0) {
            close(fd);
            return -1;
        }
        if (n == 0) break;
        total += (long)n;
        if (total > RSI_BUILD_MAX_ARTIFACT) {
            close(fd);
            return -1;
        }
        sha256_update(&ctx, buf, (size_t)n);
    }
    if (close(fd) != 0 || total == 0) return -1;
    sha256_final(&ctx, digest);
    to_hex(digest, out_hex);
    return 0;
}

int rsi_build_candidate(const RsiBuildRequest* request, char* out,
                        long out_cap, RsiBuildResult* result) {
    OsSandboxPolicy policy;
    OsSandboxResult run;
    struct stat st;
    size_t i;
    int n;

    if (!result) return -1;
    memset(result, 0, sizeof(*result));
    if (out && out_cap > 0) out[0] = '\0';
    if (!request || (out_cap < 0) || (out_cap > 0 && !out)) return -1;
    if (!request->source || request->source_len == 0 ||
        request->source_len > RSI_BUILD_MAX_SOURCE) {
        return -1;
    }
    for (i = 0; i < request->source_len; i++) {
        if (request->source[i] == 0) return -1;
    }
    if (!valid_hex_digest(request->expected_digest_hex) ||
        !absolute_path(request->compiler_path) ||
        !absolute_path(request->workdir) ||
        request->timeout_ms < RSI_BUILD_MIN_TIMEOUT_MS ||
        request->timeout_ms > RSI_BUILD_MAX_TIMEOUT_MS) {
        return -1;
    }
    if (stat(request->workdir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        return -1;
    }

    /* Digest binding first: nothing is written and no compiler
     * runs unless the exact bytes match the expected digest. */
    if (rsi_build_digest_hex(request->source, request->source_len,
                             result->source_digest_hex) != 0) {
        return -1;
    }
    if (!constant_time_equal(result->source_digest_hex,
                             request->expected_digest_hex,
                             RSI_BUILD_DIGEST_HEX_LEN - 1)) {
        return -1;
    }
    result->digest_match = 1;

    if (!os_sandbox_available()) return -1;

    n = snprintf(result->source_path, sizeof(result->source_path),
                 "%s/candidate-%.16s.c", request->workdir,
                 result->source_digest_hex);
    if (n < 0 || n >= (int)sizeof(result->source_path)) {
        result->source_path[0] = '\0';
        return -1;
    }
    n = snprintf(result->artifact_path, sizeof(result->artifact_path),
                 "%s/candidate-%.16s.bin", request->workdir,
                 result->source_digest_hex);
    if (n < 0 || n >= (int)sizeof(result->artifact_path)) {
        result->source_path[0] = '\0';
        result->artifact_path[0] = '\0';
        return -1;
    }
    /* Refuse to overwrite anything, including a planted symlink. */
    if (lstat(result->artifact_path, &st) == 0) {
        result->source_path[0] = '\0';
        return -1;
    }
    if (write_source_exclusive(result->source_path, request->source,
                               request->source_len) != 0) {
        result->source_path[0] = '\0';
        return -1;
    }

    memset(&policy, 0, sizeof(policy));
    policy.timeout_ms = request->timeout_ms;
    policy.workdir = request->workdir;
    {
        char* argv[] = {(char*)request->compiler_path,
                        (char*)"-std=c11",
                        (char*)"-Wall",
                        (char*)"-Wextra",
                        (char*)"-Wpedantic",
                        (char*)"-Werror",
                        (char*)"-O2",
                        result->source_path,
                        (char*)"-o",
                        result->artifact_path,
                        (char*)"-lm",
                        NULL};
        if (os_sandbox_run(&policy, argv, out, out_cap, &run) != 0) {
            return -1;
        }
    }
    result->compiler_ran = 1;
    result->timed_out = run.timed_out;
    result->truncated = run.truncated;
    result->output_len = run.output_len;
    result->output_total = run.output_total;
    result->compiler_exit = run.exited ? run.exit_code : -1;

    if (run.exited && run.exit_code == 0 && !run.timed_out &&
        hash_artifact(result->artifact_path,
                      result->artifact_digest_hex) == 0) {
        result->built = 1;
    } else {
        result->artifact_digest_hex[0] = '\0';
    }
    return 0;
}

#endif /* !_WIN32 */
