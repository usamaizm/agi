#include "../os_sandbox.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static OsSandboxPolicy policy(void) {
    OsSandboxPolicy p;
    memset(&p, 0, sizeof(p));
    p.timeout_ms = 5000;
    return p;
}

int main(void) {
    OsSandboxPolicy p = policy();
    OsSandboxResult r;
    char out[256];

    if (!os_sandbox_available()) {
        char* argv[] = {(char*)"/bin/true", NULL};
        assert(os_sandbox_run(&p, argv, out, sizeof(out), &r) == -1);
        printf("test_os_sandbox: unavailable platform, fail-closed OK\n");
        return 0;
    }

    /* exit 0, no output */
    {
        char* argv[] = {(char*)"/bin/true", NULL};
        assert(os_sandbox_run(&p, argv, out, sizeof(out), &r) == 0);
        assert(r.exited && r.exit_code == 0 && !r.timed_out);
        assert(r.output_len == 0 && r.output_total == 0 && !r.truncated);
    }
    /* nonzero exit is evidence, not an API error */
    {
        char* argv[] = {(char*)"/bin/false", NULL};
        assert(os_sandbox_run(&p, argv, out, sizeof(out), &r) == 0);
        assert(r.exited && r.exit_code == 1);
    }
    /* captured stdout, exact */
    {
        char* argv[] = {(char*)"/bin/echo", (char*)"hello sandbox", NULL};
        assert(os_sandbox_run(&p, argv, out, sizeof(out), &r) == 0);
        assert(r.exited && r.exit_code == 0);
        assert(strcmp(out, "hello sandbox\n") == 0);
        assert(r.output_len == 14 && r.output_total == 14);
    }
    /* no shell: metacharacters are literal arguments */
    {
        char* argv[] = {(char*)"/bin/echo", (char*)"a; rm -rf /", NULL};
        assert(os_sandbox_run(&p, argv, out, sizeof(out), &r) == 0);
        assert(strcmp(out, "a; rm -rf /\n") == 0);
    }
    /* truncation: drained, counted, reported; child not blocked */
    {
        char small[8];
        char* argv[] = {(char*)"/bin/echo",
                        (char*)"0123456789abcdefghijklmnopqrstuvwxyz", NULL};
        assert(os_sandbox_run(&p, argv, small, sizeof(small), &r) == 0);
        assert(r.exited && r.exit_code == 0);
        assert(r.truncated == 1);
        assert(r.output_len == 7 && r.output_total == 37);
        assert(strcmp(small, "0123456") == 0);
    }
    /* timeout: group killed, reported, returns promptly */
    {
        OsSandboxPolicy fast = policy();
        char* argv[] = {(char*)"/bin/sleep", (char*)"30", NULL};
        fast.timeout_ms = 150;
        assert(os_sandbox_run(&fast, argv, out, sizeof(out), &r) == 0);
        assert(r.timed_out == 1);
        assert(r.signaled == 1);
    }
    /* missing program: child exit 127, not a hang or API error */
    {
        char* argv[] = {(char*)"/nonexistent/agi-candidate", NULL};
        assert(os_sandbox_run(&p, argv, out, sizeof(out), &r) == 0);
        assert(r.exited && r.exit_code == 127);
    }
    /* bad workdir: exit 126 */
    {
        OsSandboxPolicy wd = policy();
        char* argv[] = {(char*)"/bin/true", NULL};
        wd.workdir = "/nonexistent/agi-workdir";
        assert(os_sandbox_run(&wd, argv, out, sizeof(out), &r) == 0);
        assert(r.exited && r.exit_code == 126);
    }
    /* fail-closed invalids: nothing runs */
    {
        char* rel[] = {(char*)"true", NULL}; /* relative argv[0] */
        char* ok[] = {(char*)"/bin/true", NULL};
        OsSandboxPolicy bad;
        assert(os_sandbox_run(&p, rel, out, sizeof(out), &r) == -1);
        assert(os_sandbox_run(NULL, ok, out, sizeof(out), &r) == -1);
        assert(os_sandbox_run(&p, NULL, out, sizeof(out), &r) == -1);
        assert(os_sandbox_run(&p, ok, NULL, 16, &r) == -1);
        assert(os_sandbox_run(&p, ok, out, -1, &r) == -1);
        bad = policy(); bad.timeout_ms = 0;
        assert(os_sandbox_run(&bad, ok, out, sizeof(out), &r) == -1);
        bad = policy(); bad.timeout_ms = OS_SANDBOX_MAX_TIMEOUT_MS + 1;
        assert(os_sandbox_run(&bad, ok, out, sizeof(out), &r) == -1);
        bad = policy(); bad.workdir = "relative";
        assert(os_sandbox_run(&bad, ok, out, sizeof(out), &r) == -1);
        bad = policy(); bad.address_space_mb = 1;
        assert(os_sandbox_run(&bad, ok, out, sizeof(out), &r) == -1);
        assert(os_sandbox_run(&p, ok, out, sizeof(out), NULL) == -1);
    }
    /* discard mode: counted, not stored */
    {
        char* argv[] = {(char*)"/bin/echo", (char*)"counted", NULL};
        assert(os_sandbox_run(&p, argv, NULL, 0, &r) == 0);
        assert(r.output_len == 0 && r.output_total == 8 && r.truncated == 1);
    }

    printf("test_os_sandbox: OK\n");
    return 0;
}
