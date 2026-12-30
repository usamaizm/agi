#include "model_provider.h"
#include "memory_safety.h"

#include <string.h>

#define MODEL_PROVIDER_ID_MAX 64

static struct {
    char id[MODEL_PROVIDER_ID_MAX];
    AGIModelGenerateFn generate;
    void* user_data;
} active_provider;

int agi_model_provider_set(const AGIModelProvider* provider) {
    if (!provider || !provider->provider_id || !provider->generate ||
        provider->provider_id[0] == '\0' ||
        strlen(provider->provider_id) >= sizeof(active_provider.id)) {
        return -1;
    }

    safe_strcpy(active_provider.id, provider->provider_id,
                sizeof(active_provider.id));
    active_provider.generate = provider->generate;
    active_provider.user_data = provider->user_data;
    return 0;
}

void agi_model_provider_clear(void) {
    memset(&active_provider, 0, sizeof(active_provider));
}

const char* agi_model_provider_id(void) {
    return active_provider.generate ? active_provider.id : "none";
}

int agi_model_generate(const char* conversation_context,
                       const char* user_input,
                       char* output,
                       size_t output_size) {
    if (!user_input || !output || output_size == 0) return -1;
    output[0] = '\0';
    if (!active_provider.generate) return 0;

    int result = active_provider.generate(
        conversation_context ? conversation_context : "",
        user_input, output, output_size, active_provider.user_data);
    output[output_size - 1] = '\0';

    if (result != 0 || output[0] == '\0') {
        output[0] = '\0';
        return -1;
    }
    return 1;
}
