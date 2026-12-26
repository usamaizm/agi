#ifndef OS_SANDBOX_H
#define OS_SANDBOX_H

/* OS-level subprocess sandbox (lane AS).
 *
 * Infrastructure beside rsi_loop, not a registered stock module and
 * with no production caller yet. The stock sandbox.c is a policy
 * gate only and says so in its header; this module is the process
 * isolation layer underneath it, intended as the execution boundary
 * for RSI candidate build/test/evaluation runs.
 *
 * What it enforces on POSIX:
 *   - argv execution only, never a shell; argv[0] must be absolute
 *     so PATH lookup can never substitute a different program
 *   - child in its own session/process group; on timeout the whole
 *     group is SIGKILLed, so grandchildren cannot outlive the run
 *   - stdin from /dev/null; stdout+stderr merged into a capped
 *     caller buffer, excess drained and reported as truncation
 *     (a chatty child can neither block on a full pipe nor grow
 *     memory without bound)
 *   - rlimits: CPU seconds, address space, file size, open files,
 *     core dumps off; environment cleared except a fixed PATH
 *   - optional working directory; fail-closed if it cannot enter
 *
 * Honest limits: this is resource/process isolation, not a
 * filesystem or network jail. The child runs as the same user and
 * can read/write whatever that user can, and can use the network.
 * Namespace/seccomp/landlock confinement is a later slice and is
 * not claimed here. On Windows the run API fails closed as
 * unavailable rather than pretending isolation exists.
 */

#define OS_SANDBOX_MAX_ARGS 64
#define OS_SANDBOX_MAX_ARG_LEN 1024
#define OS_SANDBOX_MIN_TIMEOUT_MS 10
#define OS_SANDBOX_MAX_TIMEOUT_MS 60000
#define OS_SANDBOX_MAX_OUTPUT 1048576

typedef struct {
    int timeout_ms;        /* wall clock, 10..60000 */
    int cpu_seconds;       /* RLIMIT_CPU, 1..60; 0 = derive from timeout */
    long address_space_mb; /* RLIMIT_AS, 16..8192; 0 = no explicit cap */
    long file_size_mb;     /* RLIMIT_FSIZE, 1..1024; 0 = no explicit cap */
    const char* workdir;   /* NULL = inherit; must be absolute if set */
} OsSandboxPolicy;

typedef struct {
    int exited;       /* 1 if the child exited normally */
    int exit_code;    /* valid when exited */
    int signaled;     /* 1 if killed by a signal */
    int term_signal;  /* valid when signaled */
    int timed_out;    /* 1 if the wall-clock deadline killed the group */
    int truncated;    /* 1 if output exceeded the caller buffer */
    long output_len;  /* bytes stored in the caller buffer */
    long output_total; /* bytes the child produced in total */
} OsSandboxResult;

/* 1 when this platform can actually enforce the policy (POSIX),
 * 0 when runs fail closed as unavailable (Windows). */
int os_sandbox_available(void);

/* Run argv (NULL-terminated, argv[0] absolute) under policy,
 * capturing merged stdout+stderr into out[0..out_cap). out may be
 * NULL only when out_cap is 0 (output counted, then discarded).
 * Returns 0 when the child ran (whatever its exit status; read
 * result), -1 fail-closed on invalid input or spawn failure with
 * result zeroed and out untouched beyond a NUL at out[0] when
 * out_cap > 0. A nonzero child exit is evidence, not an API error. */
int os_sandbox_run(const OsSandboxPolicy* policy, char* const argv[],
                   char* out, long out_cap, OsSandboxResult* result);

#endif
