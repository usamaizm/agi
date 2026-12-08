#ifndef AI_H
#define AI_H

#include "module.h"
#include "agi.h"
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

AIState* ai_module_state(void);
Module* ai_module(void);

#endif
