#include "app_cli.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static AppCliRequest parse(int argc, char **argv, int expected_result) {
    AppCliRequest request;
    int result = app_cli_parse(argc, argv, &request, stderr);
    assert(result == expected_result);
    return request;
}

static void assert_help_contains(const char *topic, const char *expected) {
    FILE *help = tmpfile();
    assert(help != NULL);
    app_cli_print_help(help, "agi", topic);
    rewind(help);
    char output[2048] = {0};
    size_t count = fread(output, 1, sizeof(output) - 1, help);
    output[count] = '\0';
    assert(strstr(output, expected) != NULL);
    fclose(help);
}

int main(void) {
    {
        char *argv[] = {"agi"};
        AppCliRequest r = parse(1, argv, 0);
        assert(r.action == APP_CLI_RUN);
        assert(r.mode == APP_RUNTIME_TERMINAL);
    }
    {
        char *argv[] = {"agi", "chat"};
        AppCliRequest r = parse(2, argv, 0);
        assert(r.action == APP_CLI_RUN);
        assert(r.mode == APP_RUNTIME_TERMINAL);
    }
    {
        char *argv[] = {"agi", "run", "--mode", "reactor"};
        AppCliRequest r = parse(4, argv, 0);
        assert(r.action == APP_CLI_RUN);
        assert(r.mode == APP_RUNTIME_REACTOR);
    }
    {
        char *argv[] = {"agi", "run", "--mode=autonomous"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_RUN);
        assert(r.mode == APP_RUNTIME_AUTONOMOUS);
    }
    {
        char *argv[] = {"agi", "--mode", "terminal"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_RUN);
        assert(r.mode == APP_RUNTIME_TERMINAL);
    }
    {
        char *argv[] = {"agi", "modules", "list"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_MODULES_LIST);
    }
    {
        char *argv[] = {"agi", "config", "show"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_CONFIG_SHOW);
    }
    {
        char *argv[] = {"agi", "models", "list"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_MODELS_LIST);
    }
    {
        char *argv[] = {"agi", "integrations", "list"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_INTEGRATIONS_LIST);
    }
    {
        char *argv[] = {"agi", "status"};
        AppCliRequest r = parse(2, argv, 0);
        assert(r.action == APP_CLI_STATUS);
    }
    {
        char *argv[] = {"agi", "doctor"};
        AppCliRequest r = parse(2, argv, 0);
        assert(r.action == APP_CLI_DOCTOR);
    }
    /* First-slice commands: contextual help, no stray arguments. */
    {
        char *argv[] = {"agi", "help"};
        AppCliRequest r = parse(2, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(r.help_topic[0] == '\0');
    }
    {
        char *argv[] = {"agi", "--help"};
        AppCliRequest r = parse(2, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(r.help_topic[0] == '\0');
    }
    {
        char *argv[] = {"agi", "help", "chat"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "chat") == 0);
    }
    {
        char *argv[] = {"agi", "help", "status"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "status") == 0);
    }
    {
        char *argv[] = {"agi", "help", "doctor"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "doctor") == 0);
    }
    {
        char *argv[] = {"agi", "chat", "--help"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "chat") == 0);
    }
    {
        char *argv[] = {"agi", "status", "--help"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "status") == 0);
    }
    {
        char *argv[] = {"agi", "doctor", "--help"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "doctor") == 0);
    }
    {
        char *argv[] = {"agi", "chat", "extra"};
        (void)parse(3, argv, -1);
    }
    {
        char *argv[] = {"agi", "status", "extra"};
        (void)parse(3, argv, -1);
    }
    {
        char *argv[] = {"agi", "doctor", "extra"};
        (void)parse(3, argv, -1);
    }
    {
        char *argv[] = {"agi", "unknown-command"};
        (void)parse(2, argv, -1);
    }
    {
        char *argv[] = {"agi", "--version"};
        AppCliRequest r = parse(2, argv, 0);
        assert(r.action == APP_CLI_VERSION);
    }
    {
        char *argv[] = {"agi", "help", "run"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "run") == 0);
    }
    {
        char *argv[] = {"agi", "modules", "--help"};
        AppCliRequest r = parse(3, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "modules") == 0);
    }
    {
        char *argv[] = {"agi", "help", "modules", "list"};
        AppCliRequest r = parse(4, argv, 0);
        assert(r.action == APP_CLI_HELP);
        assert(strcmp(r.help_topic, "modules list") == 0);
    }
    {
        char *argv[] = {"agi", "run"};
        (void)parse(2, argv, -1);
    }
    {
        char *argv[] = {"agi", "run", "--mode", "reactor", "--mode", "terminal"};
        (void)parse(6, argv, -1);
    }
    {
        char *argv[] = {"agi", "--mode", "unknown"};
        (void)parse(3, argv, -1);
    }
    {
        char *argv[] = {"agi", "-i"};
        (void)parse(2, argv, -1);
    }
    {
        char *argv[] = {"agi", "-a"};
        (void)parse(2, argv, -1);
    }
    {
        char *argv[] = {"agi", "modules", "enable", "vision"};
        (void)parse(4, argv, -1);
    }
    {
        char *argv[] = {"agi", "start", "--background"};
        (void)parse(3, argv, -1);
    }

    assert_help_contains("modules", "agi modules list");
    assert_help_contains(NULL, "chat");
    assert_help_contains(NULL, "status");
    assert_help_contains(NULL, "doctor");
    assert_help_contains("chat", "Usage: agi chat");
    assert_help_contains("status", "Usage: agi status");
    assert_help_contains("doctor", "Usage: agi doctor");

    puts("app CLI parser tests passed");
    return 0;
}
