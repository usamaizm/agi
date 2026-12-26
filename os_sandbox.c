#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include "os_sandbox.h"

#include <string.h>

#if defined(_WIN32)

int os_sandbox_available(void) { return 0; }

int os_sandbox_run(const OsSandboxPolicy* policy, char* const argv[],
                   char* out, long out_cap, OsSandboxResult* result) {
    (void)policy;
    (void)argv;
    if (result) memset(result, 0, sizeof(*result));
    if (out && out_cap > 0) out[0] = '\0';
    return -1; /* fail closed: no isolation claim without enforcement */
}

#else

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int os_sandbox_available(void) { return 1; }

static int policy_valid(const OsSandboxPolicy* p, char* const argv[],
                        const char* out, long out_cap) {
    int i;
    if (!p || !argv || !argv[0]) return 0;
    if (argv[0][0] != '/') return 0; /* absolute: no PATH substitution */
    for (i = 0; argv[i]; i++) {
        if (i >= OS_SANDBOX_MAX_ARGS) return 0;
        if (strlen(argv[i]) > OS_SANDBOX_MAX_ARG_LEN) return 0;
    }
    if (p->timeout_ms < OS_SANDBOX_MIN_TIMEOUT_MS ||
        p->timeout_ms > OS_SANDBOX_MAX_TIMEOUT_MS) return 0;
    if (p->cpu_seconds < 0 || p->cpu_seconds > 60) return 0;
    if (p->address_space_mb != 0 &&
        (p->address_space_mb < 16 || p->address_space_mb > 8192)) return 0;
    if (p->file_size_mb < 0 || p->file_size_mb > 1024) return 0;
    if (p->workdir && p->workdir[0] != '/') return 0;
    if (out_cap < 0 || out_cap > OS_SANDBOX_MAX_OUTPUT) return 0;
    if (out_cap > 0 && !out) return 0;
    return 1;
}

static long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

static void set_limit(int resource, unsigned long long value) {
    struct rlimit rl;
    rl.rlim_cur = (rlim_t)value;
    rl.rlim_max = (rlim_t)value;
    (void)setrlimit(resource, &rl);
}

int os_sandbox_run(const OsSandboxPolicy* policy, char* const argv[],
                   char* out, long out_cap, OsSandboxResult* result) {
    int pipefd[2];
    pid_t pid;
    long deadline;
    int status = 0;
    int reaped = 0;
    int pipe_open = 1;

    if (!result) return -1;
    memset(result, 0, sizeof(*result));
    if (out && out_cap > 0) out[0] = '\0';
    if (!policy_valid(policy, argv, out, out_cap)) return -1;
    if (pipe(pipefd) != 0) return -1;

    pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }
    if (pid == 0) {
        /* Child: new session so the parent can kill the whole group. */
        int devnull;
        char* const envp[] = {(char*)"PATH=/usr/bin:/bin", NULL};
        int cpu = policy->cpu_seconds;
        if (cpu == 0) cpu = policy->timeout_ms / 1000 + 1;
        (void)setsid();
        if (policy->workdir && chdir(policy->workdir) != 0) _exit(126);
        devnull = open("/dev/null", O_RDONLY);
        if (devnull >= 0) {
            (void)dup2(devnull, STDIN_FILENO);
            if (devnull > STDERR_FILENO) close(devnull);
        }
        (void)dup2(pipefd[1], STDOUT_FILENO);
        (void)dup2(pipefd[1], STDERR_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);
        set_limit(RLIMIT_CPU, (unsigned long long)cpu);
        set_limit(RLIMIT_CORE, 0);
        set_limit(RLIMIT_NOFILE, 256);
        if (policy->address_space_mb > 0)
            set_limit(RLIMIT_AS,
                      (unsigned long long)policy->address_space_mb * 1048576ULL);
        if (policy->file_size_mb > 0)
            set_limit(RLIMIT_FSIZE,
                      (unsigned long long)policy->file_size_mb * 1048576ULL);
        execve(argv[0], argv, envp);
        _exit(127); /* exec failed: evidence in exit code, not a hang */
    }

    close(pipefd[1]);
    deadline = now_ms() + policy->timeout_ms;
    while (pipe_open || !reaped) {
        long remaining = deadline - now_ms();
        if (remaining <= 0 && !reaped) {
            result->timed_out = 1;
            (void)kill(-pid, SIGKILL); /* whole process group */
            (void)kill(pid, SIGKILL);
            /* fall through to reap; pipe drains to EOF as group dies */
            deadline = now_ms() + 1000; /* bounded grace for EOF/reap */
            remaining = 1000;
            if (result->timed_out && !pipe_open) {
                /* already killed once; avoid a second deadline loop */
            }
        }
        if (pipe_open) {
            struct pollfd pfd;
            int pr;
            pfd.fd = pipefd[0];
            pfd.events = POLLIN;
            pfd.revents = 0;
            pr = poll(&pfd, 1, remaining > 50 ? 50 : (int)remaining);
            if (pr > 0 && (pfd.revents & (POLLIN | POLLHUP | POLLERR))) {
                char buf[4096];
                ssize_t n = read(pipefd[0], buf, sizeof(buf));
                if (n > 0) {
                    long room = out_cap > 0 ? (out_cap - 1) - result->output_len : 0;
                    long take = n < room ? (long)n : room;
                    if (take > 0 && out) {
                        memcpy(out + result->output_len, buf, (size_t)take);
                        result->output_len += take;
                        out[result->output_len] = '\0';
                    }
                    result->output_total += (long)n;
                    if (result->output_total > result->output_len)
                        result->truncated = 1;
                } else if (n == 0) {
                    pipe_open = 0;
                } else if (errno != EINTR && errno != EAGAIN) {
                    pipe_open = 0;
                }
            } else if (pr < 0 && errno != EINTR) {
                pipe_open = 0;
            }
        }
        if (!reaped) {
            pid_t w = waitpid(pid, &status, WNOHANG);
            if (w == pid) reaped = 1;
            else if (w < 0 && errno != EINTR) reaped = 1;
            else if (!pipe_open) {
                /* No more output; block briefly for exit, deadline
                 * check above still kills a silent hung child. */
                struct timespec ts;
                ts.tv_sec = 0;
                ts.tv_nsec = 5000000L;
                nanosleep(&ts, NULL);
            }
        }
        if (result->timed_out && reaped && !pipe_open) break;
        if (result->timed_out && now_ms() > deadline) {
            /* Grace expired: stop reading, reap blocking (group was
             * SIGKILLed, so this cannot hang on the child itself). */
            if (pipe_open) {
                close(pipefd[0]);
                pipe_open = 0;
            }
            if (!reaped) {
                while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
                }
                reaped = 1;
            }
            break;
        }
    }
    if (pipe_open) close(pipefd[0]);
    if (WIFEXITED(status)) {
        result->exited = 1;
        result->exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result->signaled = 1;
        result->term_signal = WTERMSIG(status);
    }
    return 0;
}

#endif
