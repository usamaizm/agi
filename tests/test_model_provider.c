#include "model_provider.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int stub_generate(const char* context, const char* input,
                         char* output, size_t output_size, void* user_data) {
    const char* prefix = (const char*)user_data;
    if (strcmp(context, "prior turn") != 0) return -1;
    snprintf(output, output_size, "%s%s", prefix, input);
    return 0;
}

static int failing_generate(const char* context, const char* input,
                            char* output, size_t output_size, void* user_data) {
    (void)context;
    (void)input;
    (void)output;
    (void)output_size;
    (void)user_data;
    return -1;
}

int main(void) {
    char output[64];
    agi_model_provider_clear();

    assert(agi_model_generate("", "hello", output, sizeof(output)) == 0);
    assert(strcmp(agi_model_provider_id(), "none") == 0);

    AGIModelProvider provider = {"test-provider", stub_generate, "mock:"};
    assert(agi_model_provider_set(&provider) == 0);
    assert(strcmp(agi_model_provider_id(), "test-provider") == 0);
    assert(agi_model_generate("prior turn", "hello", output, sizeof(output)) == 1);
    assert(strcmp(output, "mock:hello") == 0);

    AGIModelProvider failing = {"failing-provider", failing_generate, NULL};
    assert(agi_model_provider_set(&failing) == 0);
    strcpy(output, "stale");
    assert(agi_model_generate("", "hello", output, sizeof(output)) == -1);
    assert(output[0] == '\0');

    assert(agi_model_provider_set(NULL) == -1);
    agi_model_provider_clear();
    assert(agi_model_generate("", "hello", output, sizeof(output)) == 0);
    return 0;
}
