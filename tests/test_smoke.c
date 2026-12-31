/*
 * Smoke test for the one-shot command path (legacy REPL removed).
 * Plain agi prints status; teach/query/perceive/plan/stats/save/load
 * are single invocations. State files are removed first so reruns
 * are hermetic. Run from repository root; ./agi must exist.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "module_registry.h"

static const char *const state_files[] = {
    "state.kb", "ltm.dat", "agi_log.txt", "knowledge.dat", "cognition.dat", "memory.dat",
    "wm.dat", "episodes.dat", "counterfactuals.dat", "semantic_web.dat",
    "knowledge_graph.dat", "learning.dat",
};

static void clean_state_files(void) {
    for (size_t i = 0; i < sizeof(state_files) / sizeof(state_files[0]); i++) {
        unlink(state_files[i]);
    }
}

static int run_cli_command_forbidden(const char *name, const char *command,
                                     const char *expected,
                                     const char *forbidden,
                                     int expected_exit) {
    FILE *pipe = popen(command, "r");
    if (!pipe) {
        fprintf(stderr, "FAIL [%s]: popen failed\n", name);
        return 1;
    }

    /* Runtime commands print full init logs; drain the pipe fully
     * or the child dies with SIGPIPE. */
    size_t capacity = 65536, length = 0;
    char *output = malloc(capacity);
    if (!output) { pclose(pipe); return 1; }
    for (;;) {
        if (length + 4096 + 1 > capacity) {
            capacity *= 2;
            char *grown = realloc(output, capacity);
            if (!grown) { free(output); pclose(pipe); return 1; }
            output = grown;
        }
        size_t got = fread(output + length, 1, 4096, pipe);
        length += got;
        if (got < 4096) break;
    }
    output[length] = '\0';
    int status = pclose(pipe);
    int failures = 0;

    if (!WIFEXITED(status) || WEXITSTATUS(status) != expected_exit) {
        fprintf(stderr, "FAIL [%s]: expected exit %d, got status %d\n",
                name, expected_exit, status);
        failures++;
    }
    if (expected && !strstr(output, expected)) {
        fprintf(stderr, "FAIL [%s]: missing output: %s\n", name, expected);
        failures++;
    }
    if (forbidden && strstr(output, forbidden)) {
        fprintf(stderr, "FAIL [%s]: forbidden output present: %s\n",
                name, forbidden);
        failures++;
    }
    if (failures == 0) {
        printf("ok [%s]\n", name);
    } else {
        fprintf(stderr, "--- output for [%s] ---\n%s\n--- end ---\n",
                name, output);
    }
    free(output);
    return failures;
}

static int run_cli_command(const char *name, const char *command,
                           const char *expected, int expected_exit) {
    return run_cli_command_forbidden(name, command, expected, NULL,
                                     expected_exit);
}

int main(void) {
    if (access("./agi", X_OK) != 0) {
        fprintf(stderr, "FAIL: ./agi not found or not executable\n");
        return 1;
    }
    int failures = 0;
    clean_state_files();
    failures += run_cli_command("plain-status", "./agi",
                                "Interface: one-shot commands", 0);
    failures += run_cli_command("know-before", "./agi know 2>/dev/null",
                                "I know 11 facts:", 0);
    failures += run_cli_command("teach", "./agi teach sky=blue 2>/dev/null",
                                "I will remember the complete rule: sky=blue", 0);
    failures += run_cli_command("know-after", "./agi know 2>/dev/null",
                                "I know 12 facts:", 0);
    failures += run_cli_command("perceive", "./agi perceive water causes fire 2>/dev/null",
                                "[AGI] Water relates to", 0);
    failures += run_cli_command("relations", "./agi relations 2>/dev/null",
                                "water --causal--> fire", 0);
    failures += run_cli_command("stats", "./agi stats 2>/dev/null",
                                "[AGI] Stats:", 0);
    failures += run_cli_command("query", "./agi query sky taught blue 2>/dev/null",
                                "ask: sky taught blue ->", 0);
    failures += run_cli_command("plan", "./agi plan sky 2>/dev/null",
                                "Step offered, not executed", 0);
    failures += run_cli_command("save", "./agi save 2>/dev/null",
                                "Application state saved", 0);
    failures += run_cli_command("load", "./agi load 2>/dev/null",
                                "Application state loaded", 0);
    failures += run_cli_command("safety", "./agi safety 2>/dev/null",
                                "Enforcement:   NOT CONNECTED", 0);
    failures += run_cli_command("feedback", "./agi feedback: good 2>/dev/null",
                                "I am learning.", 0);
    /* Legacy interactive surface must be rejected, never reinterpreted. */
    failures += run_cli_command("chat-removed", "./agi chat >/dev/null 2>&1; echo $?",
                                "2", 0);
    int legacy_i_status = system("./agi -i >/dev/null 2>&1");
    int legacy_a_status = system("./agi -a >/dev/null 2>&1");
    int legacy_t_status = system("./agi --mode terminal >/dev/null 2>&1");
    if (!WIFEXITED(legacy_i_status) || WEXITSTATUS(legacy_i_status) != 2 ||
        !WIFEXITED(legacy_a_status) || WEXITSTATUS(legacy_a_status) != 2 ||
        !WIFEXITED(legacy_t_status) || WEXITSTATUS(legacy_t_status) != 2) {
        fprintf(stderr, "FAIL [retired-switches]: -i, -a, --mode terminal must exit 2\n");
        failures++;
    } else {
        printf("ok [retired-switches]\n");
    }
    /* Quiet one-shot default: result only, no init/shutdown log.
     * --verbose and AGI_VERBOSE=1 restore the full log. */
    failures += run_cli_command_forbidden(
        "quiet-teach", "./agi teach grass=green 2>/dev/null",
        "I will remember the complete rule: grass=green",
        "Registered module", 0);
    failures += run_cli_command_forbidden(
        "quiet-query", "./agi query sky taught blue 2>/dev/null",
        "ask: sky taught blue ->", "Shutting down", 0);
    failures += run_cli_command(
        "verbose-flag", "./agi --verbose know 2>/dev/null",
        "Registered module", 0);
    failures += run_cli_command(
        "verbose-env", "AGI_VERBOSE=1 ./agi know 2>/dev/null",
        "Shutting down", 0);
    failures += run_cli_command_forbidden(
        "verbose-env-off", "AGI_VERBOSE=0 ./agi know 2>/dev/null",
        "I know", "Registered module", 0);
    failures += run_cli_command("cli-version", "./agi --version",
                                "AGI Kernel v0.1.0", 0);
    failures += run_cli_command("cli-status", "./agi status",
                                "Runtime: not started", 0);
    failures += run_cli_command("cli-modules-list", "./agi modules list",
                                "cognition", 0);
    failures += run_cli_command("cli-modules-list-alias",
                                "./agi modules list",
                                "containers (alias of container)", 0);
    failures += run_cli_command("cli-modules-show-alias",
                                "./agi modules show containers",
                                "alias of canonical module container", 0);
    failures += run_cli_command("cli-modules-show-canonical",
                                "./agi modules show compile",
                                "canonical module; aliases:", 0);
    failures += run_cli_command("cli-modules-show-plain",
                                "./agi modules show cognition",
                                "compiled module, no alias mapping", 0);
    failures += run_cli_command("cli-modules-show-unknown",
                                "./agi modules show no_such_module 2>&1",
                                "Unknown module: no_such_module", 1);
    failures += run_cli_command("cli-models-list", "./agi models list",
                                "Active model provider: none", 0);
    failures += run_cli_command("cli-config-show", "./agi config show",
                                "AGI_SENSOR_INTERVAL_MS=1000", 0);
    failures += run_cli_command("cli-integrations-list", "./agi integrations list",
                                "No external integration manager", 0);
    failures += run_cli_command("cli-doctor", "./agi doctor",
                                "one-shot command interface is available", 0);
    failures += run_cli_command("cli-doctor-transport", "./agi doctor",
                                "NOT AVAILABLE: Ethernet UDP transport", 0);
    failures += run_cli_command("cli-doctor-alias-table", "./agi doctor",
                                "module alias table valid", 0);
    failures += run_cli_command("cli-doctor-invalid-config",
                                "AGI_SENSOR_INTERVAL_MS=0 ./agi doctor 2>&1",
                                "must be a positive integer", 1);
    clean_state_files();
    if (failures > 0) {
        fprintf(stderr, "smoke test: %d command(s) failed\n", failures);
        return 1;
    }
    printf("smoke test: all commands passed\n");
    return 0;
}
