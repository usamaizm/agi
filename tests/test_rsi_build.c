#include "../os_sandbox.h"
#include "../rsi_build.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char* find_compiler(void) {
    static const char* candidates[] = {"/usr/bin/cc", "/usr/bin/gcc",
                                       "/usr/bin/clang", "/bin/cc", NULL};
    int i;
    for (i = 0; candidates[i]; i++) {
        if (access(candidates[i], X_OK) == 0) return candidates[i];
    }
    return NULL;
}

static RsiBuildRequest request_for(const char* source, const char* digest,
                                   const char* compiler,
                                   const char* workdir) {
    RsiBuildRequest req;
    memset(&req, 0, sizeof(req));
    req.source = (const unsigned char*)source;
    req.source_len = strlen(source);
    req.expected_digest_hex = digest;
    req.compiler_path = compiler;
    req.workdir = workdir;
    req.timeout_ms = 30000;
    return req;
}

int main(void) {
    char dir_template[] = "/tmp/agi-rsi-build-XXXXXX";
    char* workdir;
    const char* compiler = find_compiler();
    const char* good = "int main(void) { return 42; }\n";
    const char* bad = "int main(void) { return ; }\n";
    char good_digest[RSI_BUILD_DIGEST_HEX_LEN];
    char bad_digest[RSI_BUILD_DIGEST_HEX_LEN];
    char out[4096];
    RsiBuildResult r;
    RsiBuildRequest req;
    struct stat st;

    /* digest helper: deterministic, input-validated */
    assert(rsi_build_digest_hex((const unsigned char*)good, strlen(good),
                                good_digest) == 0);
    assert(strlen(good_digest) == 64);
    assert(rsi_build_digest_hex(NULL, 1, good_digest) == -1);
    assert(rsi_build_digest_hex((const unsigned char*)good, 0,
                                good_digest) == -1);
    assert(rsi_build_digest_hex((const unsigned char*)bad, strlen(bad),
                                bad_digest) == 0);
    assert(strcmp(good_digest, bad_digest) != 0);

    if (!os_sandbox_available() || !compiler) {
        printf("test_rsi_build: sandbox/compiler unavailable, "
               "digest checks OK\n");
        return 0;
    }

    workdir = mkdtemp(dir_template);
    assert(workdir != NULL);

    /* digest mismatch: fail closed, nothing written, nothing run */
    req = request_for(good, bad_digest, compiler, workdir);
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == -1);
    assert(r.digest_match == 0 && r.compiler_ran == 0 && r.built == 0);
    assert(r.source_path[0] == '\0');
    {
        char path[RSI_BUILD_PATH_MAX];
        snprintf(path, sizeof(path), "%s/candidate-%.16s.c", workdir,
                 good_digest);
        assert(stat(path, &st) != 0);
    }

    /* invalid inputs fail closed */
    req = request_for(good, good_digest, "cc", workdir);
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == -1);
    req = request_for(good, good_digest, compiler, "relative/dir");
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == -1);
    req = request_for(good, "not-a-digest", compiler, workdir);
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == -1);
    req = request_for(good, good_digest, compiler, workdir);
    req.timeout_ms = 1;
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == -1);
    assert(rsi_build_candidate(NULL, out, sizeof(out), &r) == -1);
    assert(rsi_build_candidate(&req, out, sizeof(out), NULL) == -1);

    /* good candidate builds; artifact hashed; never executed
     * (main returns 42, but built is about compilation only) */
    req = request_for(good, good_digest, compiler, workdir);
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == 0);
    assert(r.digest_match == 1 && r.compiler_ran == 1 && r.built == 1);
    assert(r.compiler_exit == 0 && r.timed_out == 0);
    assert(strcmp(r.source_digest_hex, good_digest) == 0);
    assert(strlen(r.artifact_digest_hex) == 64);
    assert(stat(r.source_path, &st) == 0);
    assert((st.st_mode & 0777) == 0600);
    assert(stat(r.artifact_path, &st) == 0 && st.st_size > 0);

    /* second build of same digest refuses to overwrite */
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == -1);
    assert(r.compiler_ran == 0);

    /* syntax error: compiler verdict is evidence, built stays 0 */
    req = request_for(bad, bad_digest, compiler, workdir);
    assert(rsi_build_candidate(&req, out, sizeof(out), &r) == 0);
    assert(r.digest_match == 1 && r.compiler_ran == 1 && r.built == 0);
    assert(r.compiler_exit != 0);
    assert(r.artifact_digest_hex[0] == '\0');
    assert(r.output_total > 0);

    /* cleanup */
    {
        char path[RSI_BUILD_PATH_MAX];
        snprintf(path, sizeof(path), "%s/candidate-%.16s.c", workdir,
                 good_digest);
        unlink(path);
        snprintf(path, sizeof(path), "%s/candidate-%.16s.bin", workdir,
                 good_digest);
        unlink(path);
        snprintf(path, sizeof(path), "%s/candidate-%.16s.c", workdir,
                 bad_digest);
        unlink(path);
        snprintf(path, sizeof(path), "%s/candidate-%.16s.bin", workdir,
                 bad_digest);
        unlink(path);
        rmdir(workdir);
    }

    printf("test_rsi_build: OK\n");
    return 0;
}
