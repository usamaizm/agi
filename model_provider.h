#ifndef AGI_MODEL_PROVIDER_H
#define AGI_MODEL_PROVIDER_H

#include <stddef.h>

/* Provider callback: write a NUL-terminated response into output; return 0 on success. */
typedef int (*AGIModelGenerateFn)(const char* conversation_context,
                                  const char* user_input,
                                  char* output,
                                  size_t output_size,
                                  void* user_data);

/* Provider descriptor; provider_id is copied by agi_model_provider_set(). */
typedef struct {
    const char* provider_id;
    AGIModelGenerateFn generate;
    void* user_data;
} AGIModelProvider;

/* Configure once during startup; clear only after all requests have completed. */
/* Install one process-global provider; returns 0 on success, -1 on invalid descriptor. */
int agi_model_provider_set(const AGIModelProvider* provider);
/* Clear the active provider; caller must ensure no generation call is in flight. */
void agi_model_provider_clear(void);
const char* agi_model_provider_id(void);

/* Returns 1 for a generated response, 0 when no provider is configured, -1 on error. */
int agi_model_generate(const char* conversation_context,
                       const char* user_input,
                       char* output,
                       size_t output_size);

#endif
