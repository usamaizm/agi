/* Bounded-copy migration tranche 1: safe_strcpy truncates
 * with NUL termination, and callers that must not truncate
 * (shell registration/execution) still reject oversize input
 * with state untouched. */
#include "memory_safety.h"
#include "shell.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int ok_handler(int argc, char** argv) {
    (void)argc;
    (void)argv;
    return 7;
}

int main(void) {
    char small[8];
    safe_strcpy(small, "abcdefghij", sizeof(small));
    assert(strcmp(small, "abcdefg") == 0);
    safe_strcpy(small, "abc", sizeof(small));
    assert(strcmp(small, "abc") == 0);
    safe_strcpy(small, NULL, sizeof(small));
    assert(strcmp(small, "abc") == 0);

    ShellState s;
    shell_init(&s);
    assert(shell_register_command(&s, "ping", "help",
                                  ok_handler) == 0);
    assert(shell_execute(&s, "ping") == 7);
    assert(strcmp(s.last_command, "ping") == 0);

    char oversize[256];
    memset(oversize, 'x', sizeof(oversize) - 1);
    oversize[sizeof(oversize) - 1] = '\0';
    assert(shell_execute(&s, oversize) == -1);
    assert(strcmp(s.last_command, "ping") == 0);
    assert(shell_register_command(&s, oversize, "help",
                                  ok_handler) == -1);
    assert(s.command_count == 1);

    printf("test_safe_strcpy: OK\n");
    return 0;
}
