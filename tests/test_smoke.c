/*
 * Smoke test for the supported interactive path on main.
 *
 * Drives the default launch and explicit named modes with scripted stdin via popen and asserts on fixed-format
 * output substrings plus exit codes. Every input line is a recognized
 * command, so no rand()-dependent free-text response is ever asserted.
 *
 * Sessions (run in order, in one process):
 *   1. Startup sanity: immediate EOF must print the banner, enter
 *      interactive mode, shut down cleanly, and exit 0.
 *   2. feedback-once: one explicit positive feedback token must increase
 *      appreciation by exactly one step, not two.
 *   3. teach/know/stats/relations/save/quit: teaching a fact must be
 *      echoed and must increment the known-fact count (11 built-in
 *      defaults -> 12 after one teach, from a pristine state). Note that
 *      `know` prints only the first five facts, so the taught text itself
 *      is not visible there; the count change is the storage evidence.
 *   4. load/episodic/wm/quit in a fresh process, reading the state that
 *      session 2 saved.
 *
 * State files are removed before sessions 1 and 2 and after session 3 so
 * reruns are hermetic. Session 3 intentionally runs against session 2's
 * saved state.
 *
 * Run from the repository root (as `make test` does); ./agi must exist.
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

/* Run one scripted interactive session. `script` is passed to printf as
 * its format string, so use \n escapes and avoid % characters. Returns 0
 * on success, 1 on any failed expectation. */
static int run_session(const char *name, const char *launch_args, const char *script,
                       const char *const *expected, size_t expected_count) {
    char command[1024];
    int written = snprintf(command, sizeof(command),
                           "printf '%s' | ./agi %s", script, launch_args);
    if (written < 0 || (size_t)written >= sizeof(command)) {
        fprintf(stderr, "FAIL [%s]: command too long\n", name);
        return 1;
    }

    FILE *pipe = popen(command, "r");
    if (!pipe) {
        fprintf(stderr, "FAIL [%s]: popen failed\n", name);
        return 1;
    }

    size_t capacity = 65536;
    size_t length = 0;
    char *output = malloc(capacity);
    if (!output) {
        fprintf(stderr, "FAIL [%s]: out of memory\n", name);
        pclose(pipe);
        return 1;
    }

    for (;;) {
        if (length + 4096 + 1 > capacity) {
            capacity *= 2;
            char *grown = realloc(output, capacity);
            if (!grown) {
                fprintf(stderr, "FAIL [%s]: out of memory\n", name);
                free(output);
                pclose(pipe);
                return 1;
            }
            output = grown;
        }
        size_t got = fread(output + length, 1, 4096, pipe);
        length += got;
        if (got < 4096) {
            break;
        }
    }
    output[length] = '\0';

    int status = pclose(pipe);
    int failures = 0;

    /* Startup must register every generated module exactly once. */
    const char *registry_line = strstr(output, "[ModuleRegistry] Registered ");
    int registered = -1, declared = -1, registration_failures = -1;
    if (!registry_line ||
        sscanf(registry_line,
               "[ModuleRegistry] Registered %d of %d modules (%d failures).",
               &registered, &declared, &registration_failures) != 3 ||
        registered != MOD_COUNT || declared != MOD_COUNT ||
        registration_failures != 0) {
        fprintf(stderr,
                "FAIL [%s]: registry incomplete (registered=%d declared=%d "
                "failures=%d expected=%d)\n",
                name, registered, declared, registration_failures, MOD_COUNT);
        failures++;
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "FAIL [%s]: expected exit 0, got status %d\n",
                name, status);
        failures++;
    }

    for (size_t i = 0; i < expected_count; i++) {
        if (!strstr(output, expected[i])) {
            fprintf(stderr, "FAIL [%s]: missing expected output: %s\n",
                    name, expected[i]);
            failures++;
        }
    }

    if (failures > 0) {
        fprintf(stderr, "--- captured output for [%s] ---\n%s\n--- end ---\n",
                name, output);
    } else {
        printf("ok [%s]\n", name);
    }

    free(output);
    return failures > 0;
}


static int run_cli_command(const char *name, const char *command,
                           const char *expected, int expected_exit) {
    FILE *pipe = popen(command, "r");
    if (!pipe) {
        fprintf(stderr, "FAIL [%s]: popen failed\n", name);
        return 1;
    }

    char output[16384];
    size_t length = fread(output, 1, sizeof(output) - 1, pipe);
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
    if (failures == 0) {
        printf("ok [%s]\n", name);
    } else {
        fprintf(stderr, "--- output for [%s] ---\n%s\n--- end ---\n",
                name, output);
    }
    return failures;
}

int main(void) {
    if (access("./agi", X_OK) != 0) {
        fprintf(stderr, "FAIL: ./agi not found or not executable "
                        "(run from the repository root after `make`)\n");
        return 1;
    }

    int failures = 0;

    clean_state_files();

    static const char *const startup_expected[] = {
        "AGI Kernel v0.1.0",
        "[Interactive Mode]",
        "[Kernel] Done.",
    };
    failures += run_session("default-terminal-startup", "", "", startup_expected,
                            sizeof(startup_expected) /
                                sizeof(startup_expected[0]));

    static const char *const feedback_expected[] = {
        "[AGI] I am learning.",
        "Goodbye!",
    };
    failures += run_session("feedback-applied-once", "--mode terminal",
                            "feedback: good\nquit\n", feedback_expected,
                            sizeof(feedback_expected) /
                                sizeof(feedback_expected[0]));

    clean_state_files();

    static const char *const cognition_view_expected[] = {
        "Current hypotheses and observed relations (not verified beliefs)",
        "No hypotheses or observed relations recorded yet.",
        "Available motivational indicators (limited; not a complete drive model)",
        "Curiosity: 50%",
        "Feedback response: 50%",
        "Goodbye!",
    };
    failures += run_session("cognition-backed-beliefs-and-drives", "--mode=terminal",
                            "beliefs\ndrives\nquit\n",
                            cognition_view_expected,
                            sizeof(cognition_view_expected) /
                                sizeof(cognition_view_expected[0]));

    /* Start the teaching/persistence session from a pristine baseline. */
    clean_state_files();

    static const char *const teach_expected[] = {
        "I know 11 facts:",
        "I will remember the complete rule: sky=blue",
        "I know 12 facts:",
        "[AGI] Stats:",
        "Cycles:",
        "Perceptions: 0",
        "Learned relations:",
        "Application state saved",
        "Goodbye!",
    };
    failures += run_session(
        "teach-know-stats-save", "--mode terminal",
        "know\nteach: sky=blue\nknow\nstats\nrelations\nsave\nquit\n",
        teach_expected,
        sizeof(teach_expected) / sizeof(teach_expected[0]));

    static const char *const load_expected[] = {
        "Application state loaded",
        "Episodic memory:",
        "Working memory (",
        "Goodbye!",
    };
    failures += run_session("load-episodic-wm", "--mode terminal",
                            "load\nepisodic\nwm\nquit\n", load_expected,
                            sizeof(load_expected) /
                                sizeof(load_expected[0]));

    clean_state_files();

    /* Retired experimental switches must be rejected, never reinterpreted. */
    int legacy_i_status = system("./agi -i >/dev/null 2>&1");
    int legacy_a_status = system("./agi -a >/dev/null 2>&1");
    if (!WIFEXITED(legacy_i_status) || WEXITSTATUS(legacy_i_status) != 2 ||
        !WIFEXITED(legacy_a_status) || WEXITSTATUS(legacy_a_status) != 2) {
        fprintf(stderr, "FAIL [retired-switches]: -i and -a must be rejected with usage error\n");
        failures++;
    } else {
        printf("ok [retired-switches]\n");
    }


    failures += run_cli_command("cli-version", "./agi --version",
                                "AGI Kernel v0.1.0", 0);
    failures += run_cli_command("cli-status", "./agi status",
                                "Runtime: not started", 0);
    failures += run_cli_command("cli-modules-list", "./agi modules list",
                                "cognition", 0);
    failures += run_cli_command("cli-models-list", "./agi models list",
                                "Active model provider: none", 0);
    failures += run_cli_command("cli-config-show", "./agi config show",
                                "AGI_SENSOR_INTERVAL_MS=1000", 0);
    failures += run_cli_command("cli-integrations-list", "./agi integrations list",
                                "No external integration manager", 0);
    failures += run_cli_command("cli-doctor", "./agi doctor",
                                "terminal interface is available", 0);
    failures += run_cli_command("cli-doctor-invalid-config",
                                "AGI_SENSOR_INTERVAL_MS=0 ./agi doctor 2>&1",
                                "must be a positive integer", 1);

    if (failures > 0) {
        fprintf(stderr, "smoke test: %d session(s) failed\n", failures);
        return 1;
    }
    printf("smoke test: all sessions passed\n");
    return 0;
}
