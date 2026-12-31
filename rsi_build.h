#ifndef RSI_BUILD_H
#define RSI_BUILD_H

/* RSI candidate-source build slice.
 *
 * Compiles one bounded, digest-bound candidate C source file with a
 * caller-named compiler, run through os_sandbox (argv-only, no
 * shell, own process group, rlimits, capped output, cleared
 * environment). The candidate program is NEVER executed here, and
 * the artifact is never integrated into shipped code: this slice
 * produces build evidence (exit status, capped compiler output,
 * source digest, artifact digest) for the RSI loop's sandbox
 * record, nothing more.
 *
 * Digest binding is fail-closed and ordered: the SHA-256 of the
 * exact source bytes is computed and compared (constant-time)
 * against the caller's expected digest before any file is written
 * or any compiler is spawned. A mismatch writes nothing and runs
 * nothing. Source and artifact paths are derived from the digest
 * inside a caller-supplied absolute workdir, created exclusively
 * (O_EXCL, mode 0600 for the source); a pre-existing path at either
 * location fails closed rather than being overwritten.
 *
 * CONFINEMENT CAVEAT (explicit): os_sandbox is process/resource
 * isolation, not a filesystem or network jail. The compiler runs
 * as the same user, can read/write whatever that user can, and can
 * use the network. Compiling untrusted source therefore still
 * trusts the compiler toolchain and the host account boundary;
 * candidate code itself is not executed, but a malicious source
 * could exploit compiler bugs or preprocessor/include paths
 * reachable by that user. Namespace/seccomp/landlock confinement
 * is a later slice and is not claimed here. Do not feed this
 * genuinely hostile source until that confinement exists.
 *
 * Honest limits: single translation unit, fixed flags
 * (-std=c11 -Wall -Wextra -Wpedantic -Werror -O2, -lm), no
 * candidate-supplied flags/includes/libraries, no test or
 * sanitizer run, no held-out evaluation, no promotion, no code
 * integration or revert, no production caller yet. Infrastructure
 * beside rsi_loop/rsi_exec, not a registered stock module. On
 * platforms where os_sandbox is unavailable (Windows) the build
 * fails closed before writing anything.
 */

#include <stddef.h>

#define RSI_BUILD_MAX_SOURCE 262144
#define RSI_BUILD_MAX_ARTIFACT 16777216
#define RSI_BUILD_DIGEST_HEX_LEN 65
#define RSI_BUILD_PATH_MAX 1024
#define RSI_BUILD_MIN_TIMEOUT_MS 100
#define RSI_BUILD_MAX_TIMEOUT_MS 60000

typedef struct {
    const unsigned char* source; /* exact candidate bytes, no NUL */
    size_t source_len;           /* 1..RSI_BUILD_MAX_SOURCE */
    const char* expected_digest_hex; /* 64 lowercase hex chars */
    const char* compiler_path;   /* absolute, e.g. /usr/bin/cc */
    const char* workdir;         /* absolute, must already exist */
    int timeout_ms;              /* 100..60000 */
} RsiBuildRequest;

typedef struct {
    int digest_match;   /* 1 only if source matched expected digest */
    int built;          /* 1 only if compiler exited 0 and artifact hashed */
    int compiler_ran;   /* 1 if the compiler subprocess ran */
    int compiler_exit;  /* valid when compiler_ran and exited */
    int timed_out;
    int truncated;      /* compiler output exceeded caller buffer */
    long output_len;
    long output_total;
    char source_digest_hex[RSI_BUILD_DIGEST_HEX_LEN];
    char artifact_digest_hex[RSI_BUILD_DIGEST_HEX_LEN]; /* empty unless built */
    char source_path[RSI_BUILD_PATH_MAX];   /* empty until written */
    char artifact_path[RSI_BUILD_PATH_MAX]; /* derived path, may not exist */
} RsiBuildResult;

/* SHA-256 hex digest of source bytes. Returns 0 on success,
 * -1 on invalid input. */
int rsi_build_digest_hex(const unsigned char* source, size_t source_len,
                         char out_hex[RSI_BUILD_DIGEST_HEX_LEN]);

/* Build the candidate. Compiler stdout+stderr are captured into
 * out[0..out_cap) (out may be NULL only when out_cap is 0).
 * Returns 0 when the build attempt ran (whatever the compiler's
 * verdict; read result->built), -1 fail-closed on invalid input,
 * digest mismatch, unavailable sandbox, or filesystem refusal --
 * in every -1 case no compiler ran. A compiler failure is
 * evidence, not an API error. result may not be NULL. */
int rsi_build_candidate(const RsiBuildRequest* request, char* out,
                        long out_cap, RsiBuildResult* result);

#endif
