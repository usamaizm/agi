#ifndef AI_H
#define AI_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_INPUTS 8
#define MAX_OUTPUTS 8
#define MAX_HIDDEN 16
#define MAX_NEURONS 64
#define MAX_MEMORY 32
#define MAX_CONCEPTS 128 /* must match cognition.h */
#define MAX_IMPROVEMENTS 32

typedef struct {
    float weights[MAX_INPUTS];
    float hidden_weights[MAX_HIDDEN];
    float bias;
    float activation;
    float gradient;
    float learning_rate;
    float prev_error;
} Neuron;

typedef struct {
    Neuron neurons[MAX_NEURONS];
    int neuron_count;
    float learning_rate;
    float error;
} AILayer;

typedef struct {
    char concept[64];
    float strength;
    int usage_count;
    time_t last_used;
} AIConcept;

typedef struct {
    char improvement[128];
    float impact;
    time_t timestamp;
} Improvement;

typedef struct {
    AILayer input_layer;
    AILayer hidden_layer;
    AILayer output_layer;
    int training_iterations;
    float total_error;
    int memory_count;
    struct { char key[64]; char value[256]; float strength; } memories[MAX_MEMORY];
    int concept_count;
    AIConcept concepts[MAX_CONCEPTS];
    int improvement_count;
    Improvement improvements[MAX_IMPROVEMENTS];
    float curiosity;
    float confidence;
    time_t last_self_check;
} AIState;

void ai_init(void* state);
void ai_run(void* state);
void ai_cleanup(void* state);

void ai_forward(AIState* ai);
void ai_backward(AIState* ai, float* target);
float ai_sigmoid(float x);
float ai_sigmoid_derivative(float x);

void ai_remember(AIState* ai, const char* key, const char* value);
const char* ai_recall(AIState* ai, const char* key);

void ai_add_concept(AIState* ai, const char* concept);
void ai_use_concept(AIState* ai, const char* concept);
void ai_self_improve(AIState* ai);
void ai_adapt_learning_rate(AIState* ai);

void ai_observe(AIState* ai, const char* observation);
void ai_form_hypothesis(AIState* ai, const char* new_obs);
const char* ai_predict(AIState* ai, const char* antecedent);
void ai_verify_hypothesis(AIState* ai, const char* antecedent, const char* consequent);
int ai_learn_auto(AIState* ai);
int ai_learn_auto_recurse(AIState* ai);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * concept exactly with training/error/memory/concept/
 * improvement/curiosity/confidence assertions. An empty
 * concept is a totals-only report (strength -1, usage and
 * last-used 0). Memory/improvement counts must match the
 * current contents, which stay unreported and untouched.
 * total_error is finite and >= 0 and curiosity/confidence
 * finite in [0,1], never clamped: emotion/identity read
 * these established fields, so unreported -1/NaN would
 * poison them. Nothing trains, observes, predicts, or
 * self-improves by message. */
typedef struct {
    char concept[64];
    float strength;
    int32_t usage_count;
    int64_t last_used;
    int32_t training_iterations;
    float total_error;
    int32_t memory_count;
    int32_t concept_count;
    int32_t improvement_count;
    float curiosity;
    float confidence;
    int64_t last_self_check;
} AIReportMsg;

/* Real handler (dummy-handler tranche 41): MSG_NOTIFY
 * AIReportMsg appends the producer-reported concept.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
#define AI_CMD_MAGIC 0x41494331u
typedef enum { AI_CMD_REMEMBER=1, AI_CMD_RECALL=2,
               AI_CMD_ADD_CONCEPT=3, AI_CMD_USE_CONCEPT=4 } AiCmdOp;
typedef struct { uint32_t magic; int32_t op; char key[64];
                 char value[128]; } AiCmdMsg;
/* Tranche 9: MSG_REQUEST remember / recall (0 iff found) /
 * add-concept / use-concept (existing only; unknown rejects
 * instead of silently adding). Value must be zero except for
 * REMEMBER. Nothing trains or self-improves. Remote rejects. */
int ai_handle_message(const Message* msg);

AIState* ai_module_state(void);
Module* ai_module(void);

#endif
