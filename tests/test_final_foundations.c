#include "action_gateway.h"
#include "adapter_registry.h"
#include "durable_journal.h"
#include "learning_evaluator.h"
#include "rate_limiter.h"

#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <string.h>


static int execute_action(void *context,
                          const char *action,
                          const char *resource,
                          char *result,
                          size_t result_size) {
    (void)context;
    (void)action;
    (void)resource;
    snprintf(result, result_size, "ok");
    return 0;
}

static int increment_adapter(void *context,
                             const void *input,
                             size_t input_size,
                             void *output,
                             size_t output_size) {
    (void)context;
    if (input_size != sizeof(int) || output_size < sizeof(int)) {
        return -1;
    }
    *(int *)output = *(const int *)input + 1;
    return 0;
}

static bool replay_record(void *context,
                          uint64_t sequence,
                          uint32_t type,
                          const unsigned char *payload,
                          size_t payload_size) {
    int *replayed = context;
    (void)sequence;
    assert(type == 7);
    assert(payload_size == 2);
    assert(payload[0] == 'h');
    assert(payload[1] == 'i');
    (*replayed)++;
    return true;
}

static void test_action_gateway(void) {
    PermissionManager permissions;
    permission_manager_init(&permissions);
    assert(permission_manager_set(&permissions, PERMISSION_WRITE, "file", true) == 0);
    assert(permission_manager_set(&permissions, PERMISSION_EXECUTE, "file", true) == 1);

    SandboxPolicy sandbox;
    sandbox_policy_init(&sandbox, &permissions);
    sandbox.enabled = true;

    uint64_t now_ms = 100;
    const char *idempotency_path = "test-action-gateway-idempotency.journal";
    remove(idempotency_path);
    IdempotencyStore idempotency;
    assert(idempotency_store_open(&idempotency, idempotency_path));

    TraceContext trace;
    assert(trace_context_init(&trace, "t1"));

    ActionGateway gateway;
    action_gateway_init(&gateway, &permissions, &sandbox, NULL, NULL, NULL,
                        &idempotency, &trace, &now_ms);

    ActionGatewayRequest request = {
        .permission = PERMISSION_WRITE,
        .requester = "test",
        .action = "write",
        .resource = "file",
        .idempotency_key = "k1",
        .fingerprint = "fp1",
        .approval_id = 0,
        .rate_cost = 0
    };
    char result[ACTION_GATEWAY_RESULT];

    assert(action_gateway_execute(&gateway, &request, execute_action, NULL,
                                  result, sizeof(result)));
    assert(strcmp(result, "ok") == 0);

    /* Restart the store: the successful result must survive process-local
     * memory loss and be replayed without executing the action again. */
    idempotency_store_close(&idempotency);
    assert(idempotency_store_open(&idempotency, idempotency_path));
    assert(action_gateway_execute(&gateway, &request, execute_action, NULL,
                                  result, sizeof(result)));
    assert(strcmp(result, "ok") == 0);
    assert(gateway.replayed == 1);

    /* The same caller-supplied key is isolated by authenticated requester and
     * operation scope; it must not replay another principal's result. */
    ActionGatewayRequest other_requester = request;
    other_requester.requester = "other-principal";
    assert(action_gateway_execute(&gateway, &other_requester, execute_action,
                                  NULL, result, sizeof(result)));
    assert(gateway.executed == 2);
    ActionGatewayRequest other_action = request;
    other_action.action = "write-alternate";
    assert(action_gateway_execute(&gateway, &other_action, execute_action,
                                  NULL, result, sizeof(result)));
    assert(gateway.executed == 3);
    ActionGatewayRequest conflicting = request;
    conflicting.fingerprint = "different-payload";
    assert(!action_gateway_execute(&gateway, &conflicting, execute_action,
                                   NULL, result, sizeof(result)));

    ActionGatewayRequest sensitive = {
        .permission = PERMISSION_EXECUTE,
        .requester = "test",
        .action = "execute",
        .resource = "file"
    };
    assert(!action_gateway_execute(&gateway, &sensitive, execute_action, NULL,
                                   result, sizeof(result)));
    idempotency_store_close(&idempotency);
    remove(idempotency_path);
}

static void test_action_gateway_rate_limit(void) {
    PermissionManager permissions;
    permission_manager_init(&permissions);
    assert(permission_manager_set(&permissions, PERMISSION_WRITE, "file", true) == 0);

    SandboxPolicy sandbox;
    sandbox_policy_init(&sandbox, &permissions);
    sandbox.enabled = true;

    uint64_t now_ms = 100;
    RateLimiter limiter;
    assert(rate_limiter_init(&limiter, 2.0, 1.0, now_ms));

    ActionGateway gateway;
    action_gateway_init(&gateway, &permissions, &sandbox, NULL, NULL, &limiter,
                        NULL, NULL, &now_ms);

    ActionGatewayRequest request = {
        .permission = PERMISSION_WRITE,
        .requester = "test",
        .action = "write",
        .resource = "file",
        .rate_cost = -1.0
    };
    char result[ACTION_GATEWAY_RESULT];

    assert(!action_gateway_execute(&gateway, &request, execute_action, NULL,
                                   result, sizeof(result)));
    assert(gateway.denied == 1);
    assert(rate_limiter_available(&limiter) == 2.0);
}

static void test_adapter_registry(void) {
    AdapterRegistry registry;
    adapter_registry_init(&registry);
    assert(adapter_registry_register(&registry, "inc", 1, increment_adapter, NULL));

    int input = 4;
    int output = 0;
    assert(!adapter_registry_invoke(&registry, "inc", 0, &input, sizeof(input),
                                    &output, sizeof(output)));
    assert(adapter_registry_invoke(&registry, "inc", 1, &input, sizeof(input),
                                   &output, sizeof(output)));
    assert(output == 5);
}

static void test_learning_evaluator(void) {
    LearningEvaluator evaluator;
    learning_evaluator_init(&evaluator, 3, 0.1);

    assert(learning_evaluator_decide(&evaluator, NULL) == LEARNING_HOLD);
    assert(learning_evaluator_add(&evaluator, 1, 1.2));
    assert(learning_evaluator_add(&evaluator, 1, 1.1));
    assert(learning_evaluator_add(&evaluator, 1, 1.3));

    double delta = 0;
    assert(learning_evaluator_decide(&evaluator, &delta) == LEARNING_PROMOTE);
    assert(delta > 0.1);

    learning_evaluator_init(&evaluator, 2, 0.05);
    assert(learning_evaluator_set_max_regression(&evaluator, 0.02));
    assert(learning_evaluator_add(&evaluator, 0.80, 0.95));
    assert(learning_evaluator_add(&evaluator, 0.90, 0.70));
    /* A positive macro-average cannot hide a material task regression. */
    assert(learning_evaluator_decide(&evaluator, &delta) == LEARNING_REJECT);
    assert(!learning_evaluator_set_max_regression(&evaluator, -0.1));
    assert(!learning_evaluator_add(&evaluator, 0.0, INFINITY));
}

static void test_durable_journal(void) {
    DurableJournal journal;
    assert(durable_journal_open(&journal, "test-journal.tmp"));
    remove("test-journal.tmp");

    assert(durable_journal_append(&journal, 7, "hi", 2));

    int replayed = 0;
    assert(durable_journal_replay(&journal, replay_record, &replayed) == 1);
    assert(replayed == 1);
    remove("test-journal.tmp");

    /* A two-character payload byte must contain two valid hex digits. */
    {
        FILE *file;
        char line[128];
        size_t line_length;
        remove("test-journal-malformed.tmp");
        assert(durable_journal_open(&journal, "test-journal-malformed.tmp"));
        assert(durable_journal_append(&journal, 7, "\0", 1));
        file = fopen("test-journal-malformed.tmp", "r+");
        assert(file != NULL);
        assert(fgets(line, sizeof(line), file) != NULL);
        line_length = strlen(line);
        assert(line_length >= 3 && line[line_length - 3] == '0' &&
               line[line_length - 2] == '0');
        line[line_length - 2] = 'g';
        rewind(file);
        assert(fputs(line, file) >= 0);
        assert(fclose(file) == 0);
        assert(durable_journal_replay(&journal, NULL, NULL) == 0);
        assert(journal.rejected > 0);
        remove("test-journal-malformed.tmp");
    }
}

int main(void) {
    test_action_gateway();
    test_action_gateway_rate_limit();
    test_adapter_registry();
    test_learning_evaluator();
    test_durable_journal();

    puts("final capability foundations passed");
    return 0;
}
