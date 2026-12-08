#include "ai.h"
#include "knowledge.h"
#include "language.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define AUTO_LEARN_ENABLED 1
#define HYPOTHESIS_COUNT 8
#define PATTERN_WINDOW 16
#define PREDICTION_HORIZON 4

typedef struct {
    char observation[128];
    float encoding[8];
    time_t timestamp;
} Observation;

typedef struct {
    char pattern[64];
    char prediction[64];
    float confidence;
    int support;
    time_t created;
    int verified;
} Hypothesis;

typedef struct {
    char antecedent[32];
    char consequent[32];
    float probability;
    int count;
} Association;

static Observation obs_buffer[PATTERN_WINDOW];
static int obs_head = 0;
static Hypothesis hypotheses[HYPOTHESIS_COUNT];
static int hyp_count = 0;
static Association associations[64];
static int assoc_count = 0;
static time_t last_learn_time = 0;

static AIState ai_state = {0};

float ai_sigmoid(float x) {
    if (x < -20.0f) return 0.0f;
    if (x > 20.0f) return 1.0f;
    return 1.0f / (1.0f + expf(-x));
}

float ai_sigmoid_derivative(float x) {
    float s = ai_sigmoid(x);
    return s * (1.0f - s);
}

void ai_init(void* state) {
    AIState* ai = (AIState*)state;
    ai->input_layer.neuron_count = MAX_INPUTS;
    ai->hidden_layer.neuron_count = MAX_HIDDEN;
    ai->output_layer.neuron_count = MAX_OUTPUTS;
    
    for (int i = 0; i < MAX_INPUTS; i++) {
        ai->input_layer.neurons[i].bias = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        ai->input_layer.neurons[i].learning_rate = 0.1f;
        ai->input_layer.neurons[i].activation = 0.0f;
        ai->input_layer.neurons[i].prev_error = 0.0f;
        for (int j = 0; j < MAX_HIDDEN; j++) {
            ai->input_layer.neurons[i].hidden_weights[j] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        }
    }
    
    for (int i = 0; i < MAX_HIDDEN; i++) {
        ai->hidden_layer.neurons[i].bias = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        ai->hidden_layer.neurons[i].learning_rate = 0.1f;
        ai->hidden_layer.neurons[i].activation = 0.0f;
        ai->hidden_layer.neurons[i].prev_error = 0.0f;
        for (int j = 0; j < MAX_INPUTS; j++) {
            ai->hidden_layer.neurons[i].weights[j] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        }
    }
    
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        ai->output_layer.neurons[i].bias = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        ai->output_layer.neurons[i].learning_rate = 0.1f;
        ai->output_layer.neurons[i].activation = 0.0f;
        ai->output_layer.neurons[i].prev_error = 0.0f;
        for (int j = 0; j < MAX_HIDDEN; j++) {
            ai->output_layer.neurons[i].hidden_weights[j] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        }
    }
    
    ai->training_iterations = 0;
    ai->total_error = 0.0f;
    ai->memory_count = 0;
    ai->concept_count = 0;
    ai->improvement_count = 0;
    ai->curiosity = 0.5f;
    ai->confidence = 0.5f;
    ai->last_self_check = time(NULL);
    
    obs_head = 0;
    hyp_count = 0;
    assoc_count = 0;
    last_learn_time = time(NULL);
}

void ai_observe(AIState* ai, const char* observation) {
    if (!ai || !observation || AUTO_LEARN_ENABLED == 0) return;
    
    strncpy(obs_buffer[obs_head].observation, observation, 127);
    obs_buffer[obs_head].observation[127] = '\0';
    obs_buffer[obs_head].timestamp = time(NULL);
    
    size_t len = strlen(observation);
    for (size_t i = 0; i < 8 && i < len; i++) {
        obs_buffer[obs_head].encoding[i] = (float)observation[i] / 128.0f;
    }
    for (size_t i = len; i < 8; i++) {
        obs_buffer[obs_head].encoding[i] = 0.0f;
    }
    
    obs_head = (obs_head + 1) % PATTERN_WINDOW;
    
    if (strcmp(observation, "teach:") != 0 && strlen(observation) > 2) {
        ai_form_hypothesis(ai, observation);
    }
}

void ai_form_hypothesis(AIState* ai, const char* new_obs) {
    if (!ai || !new_obs || hyp_count >= HYPOTHESIS_COUNT) return;
    
    int pcount = 0;
    for (int i = 0; i < PATTERN_WINDOW; i++) {
        if (obs_buffer[i].observation[0] != '\0') pcount++;
    }
    if (pcount < 3) return;
    
    char tokens[4][32] = {{0}};
    int tcount = 0;
    char buf[128];
    strncpy(buf, new_obs, 127);
    buf[127] = '\0';
    
    char* tok = strtok(buf, " ");
    while (tok && tcount < 4) {
        strncpy(tokens[tcount], tok, 31);
        tcount++;
        tok = strtok(NULL, " ");
    }
    
    if (tcount >= 2) {
        for (int i = 0; i < assoc_count; i++) {
            if (strcmp(associations[i].antecedent, tokens[0]) == 0) {
                associations[i].count++;
                associations[i].probability = (float)associations[i].count / (float)(associations[i].count + 2);
                return;
            }
        }
        
        if (assoc_count < 64) {
            safe_strcpy(associations[assoc_count].antecedent, tokens[0],
                        sizeof(associations[assoc_count].antecedent));
            if (tcount > 1) {
                safe_strcpy(associations[assoc_count].consequent, tokens[1],
                            sizeof(associations[assoc_count].consequent));
            } else {
                safe_strcpy(associations[assoc_count].consequent, "",
                            sizeof(associations[assoc_count].consequent));
            }
            associations[assoc_count].probability = 0.5f;
            associations[assoc_count].count = 1;
            assoc_count++;
        }
    }
    
    if (hyp_count < HYPOTHESIS_COUNT) {
        snprintf(hypotheses[hyp_count].pattern, 63, "%s -> ?", tokens[0]);
        hypotheses[hyp_count].prediction[0] = '\0';
        hypotheses[hyp_count].confidence = 0.3f;
        hypotheses[hyp_count].support = pcount;
        hypotheses[hyp_count].created = time(NULL);
        hypotheses[hyp_count].verified = 0;
        hyp_count++;
    }
    
    last_learn_time = time(NULL);
}

const char* ai_predict(AIState* ai, const char* antecedent) {
    if (!ai || !antecedent) return NULL;
    
    static char prediction[64];
    prediction[0] = '\0';
    
    float best_prob = 0.0f;
    int best_idx = -1;
    
    for (int i = 0; i < assoc_count; i++) {
        if (strncmp(associations[i].antecedent, antecedent, 8) == 0) {
            if (associations[i].probability > best_prob) {
                best_prob = associations[i].probability;
                best_idx = i;
            }
        }
    }
    
    if (best_idx >= 0 && associations[best_idx].consequent[0] != '\0') {
        snprintf(prediction, 64, "%s (%.0f%%)", associations[best_idx].consequent, best_prob * 100);
        return prediction;
    }
    
    for (int i = 0; i < hyp_count; i++) {
        if (strncmp(hypotheses[i].pattern, antecedent, strlen(antecedent)) == 0) {
            if (hypotheses[i].confidence > best_prob && hypotheses[i].prediction[0] != '\0') {
                best_prob = hypotheses[i].confidence;
                snprintf(prediction, 64, "%s (%.0f%%)", hypotheses[i].prediction, best_prob * 100);
                return prediction;
            }
        }
    }
    
    return NULL;
}

void ai_verify_hypothesis(AIState* ai, const char* antecedent, const char* consequent) {
    if (!ai || !antecedent || !consequent) return;
    
    for (int i = 0; i < assoc_count; i++) {
        if (strcmp(associations[i].antecedent, antecedent) == 0) {
            if (strcmp(associations[i].consequent, consequent) == 0) {
                associations[i].probability = 1.0f;
                associations[i].count += 3;
            } else {
                associations[i].probability *= 0.5f;
                associations[i].count = 1;
                strncpy(associations[i].consequent, consequent, 31);
            }
            return;
        }
    }
}

int ai_learn_auto(AIState* ai) {
    if (!ai || AUTO_LEARN_ENABLED == 0) return 0;
    
    int learned = 0;
    
    if (obs_head < 2) return 0;
    
    for (int i = 0; i < assoc_count; i++) {
        if (associations[i].probability < 0.9f && associations[i].count > 1) {
            associations[i].probability += 0.05f;
            if (associations[i].probability > 1.0f) associations[i].probability = 1.0f;
            if (associations[i].probability > 0.5f) learned++;
        }
    }
    
    for (int i = 0; i < hyp_count; i++) {
        if (hypotheses[i].confidence < 0.8f && hypotheses[i].support > 3) {
            hypotheses[i].confidence += 0.02f;
            if (hypotheses[i].confidence > 0.8f) hypotheses[i].confidence = 0.8f;
            learned++;
        }
    }
    
    if (time(NULL) - last_learn_time > 60) {
        learned += ai_learn_auto_recurse(ai);
    }
    
    return learned;
}

int ai_learn_auto_recurse(AIState* ai) {
    (void)ai;
    int learned = 0;
    
    for (int i = 0; i < assoc_count; i++) {
        for (int j = 0; j < assoc_count; j++) {
            if (i == j) continue;
            if (strcmp(associations[i].consequent, associations[j].antecedent) == 0 &&
                associations[i].probability > 0.6f && associations[j].probability > 0.6f) {
                
                char transit[sizeof(associations[0].antecedent) +
                             sizeof(associations[0].consequent) + 4];
                snprintf(transit, sizeof(transit), "%.*s -> %.*s",
                         (int)sizeof(associations[0].antecedent) - 1, associations[i].antecedent,
                         (int)sizeof(associations[0].consequent) - 1, associations[j].consequent);
                
                int exists = 0;
                for (int k = 0; k < hyp_count; k++) {
                    if (strncmp(hypotheses[k].pattern, transit, 40) == 0) {
                        exists = 1;
                        hypotheses[k].confidence += 0.1f;
                        if (hypotheses[k].confidence > 0.9f) hypotheses[k].confidence = 0.9f;
                        break;
                    }
                }
                
                if (!exists && hyp_count < HYPOTHESIS_COUNT) {
                    safe_strcpy(hypotheses[hyp_count].pattern, transit,
                                sizeof(hypotheses[hyp_count].pattern));
                    hypotheses[hyp_count].confidence = associations[i].probability * associations[j].probability;
                    hypotheses[hyp_count].support = 2;
                    hypotheses[hyp_count].created = time(NULL);
                    hyp_count++;
                    learned++;
                }
            }
        }
    }
    
    return learned;
}

void ai_forward(AIState* ai) {
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        float sum = ai->hidden_layer.neurons[i].bias;
        for (int j = 0; j < ai->input_layer.neuron_count; j++) {
            sum += ai->input_layer.neurons[j].activation * 
                   ai->hidden_layer.neurons[i].weights[j];
        }
        ai->hidden_layer.neurons[i].activation = ai_sigmoid(sum);
    }
    
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        float sum = ai->output_layer.neurons[i].bias;
        for (int j = 0; j < ai->hidden_layer.neuron_count; j++) {
            sum += ai->hidden_layer.neurons[j].activation * 
                   ai->output_layer.neurons[i].hidden_weights[j];
        }
        ai->output_layer.neurons[i].activation = ai_sigmoid(sum);
    }
}

void ai_backward(AIState* ai, float* target) {
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        float error = target[i] - ai->output_layer.neurons[i].activation;
        ai->output_layer.neurons[i].gradient = error * 
            ai_sigmoid_derivative(ai->output_layer.neurons[i].activation);
    }
    
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        float error = 0.0f;
        for (int j = 0; j < ai->output_layer.neuron_count; j++) {
            error += ai->output_layer.neurons[j].gradient * 
                     ai->output_layer.neurons[j].hidden_weights[i];
        }
        ai->hidden_layer.neurons[i].gradient = error * 
            ai_sigmoid_derivative(ai->hidden_layer.neurons[i].activation);
    }
    
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        for (int j = 0; j < ai->hidden_layer.neuron_count; j++) {
            ai->output_layer.neurons[i].hidden_weights[j] += 
                ai->output_layer.neurons[i].gradient * 
                ai->hidden_layer.neurons[j].activation * 
                ai->output_layer.neurons[i].learning_rate;
        }
    }
    
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        for (int j = 0; j < ai->input_layer.neuron_count; j++) {
            ai->hidden_layer.neurons[i].weights[j] += 
                ai->hidden_layer.neurons[i].gradient * 
                ai->input_layer.neurons[j].activation * 
                ai->hidden_layer.neurons[i].learning_rate;
        }
    }
    
    float total_error = 0.0f;
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        float diff = target[i] - ai->output_layer.neurons[i].activation;
        total_error += diff * diff;
    }
    ai->total_error = total_error;
}

void ai_encode_input(AIState* ai, const char* text, float* output) {
    if (!ai || !text || !output) return;
    
    size_t len = strlen(text);
    for (int i = 0; i < MAX_INPUTS; i++) {
        output[i] = 0.0f;
    }
    
    for (size_t i = 0; i < len && i < MAX_INPUTS; i++) {
        output[i] = (float)text[i] / 128.0f;
    }
    
    int word_count = 0;
    for (int i = 0; text[i]; i++) {
        if (text[i] == ' ') word_count++;
    }
    if (len > 0) word_count++;
    
    if (MAX_INPUTS > 1 && word_count < MAX_INPUTS) {
        output[MAX_INPUTS - 1] = (float)word_count / 10.0f;
    }
}

int ai_decode_output(AIState* ai, float* output, char* text, int max_len) {
    if (!ai || !output || !text || max_len <= 0) return 0;
    
    float threshold = 0.5f;
    int count = 0;
    text[0] = '\0';
    
    for (int i = 0; i < MAX_OUTPUTS && count < max_len - 1; i++) {
        if (output[i] > threshold) {
            text[count++] = (char)(output[i] * 26 + 'a');
        }
    }
    text[count] = '\0';
    
    return count;
}

void ai_train_on_io(AIState* ai, const char* input_text, const char* target_text) {
    if (!ai || !input_text || !target_text) return;
    
    float input_enc[MAX_INPUTS] = {0};
    float target_enc[MAX_OUTPUTS] = {0};
    
    ai_encode_input(ai, input_text, input_enc);
    
    size_t tlen = strlen(target_text);
    for (size_t i = 0; i < MAX_OUTPUTS && i < tlen; i++) {
        target_enc[i] = (float)target_text[i] / 128.0f;
    }
    
    for (int i = 0; i < MAX_INPUTS; i++) {
        ai->input_layer.neurons[i].activation = input_enc[i];
    }
    
    ai_forward(ai);
    ai_backward(ai, target_enc);
}

const char* ai_think(AIState* ai, const char* input_text) {
    if (!ai || !input_text) return NULL;
    
    static char response[128];
    
    float input_enc[MAX_INPUTS] = {0};
    ai_encode_input(ai, input_text, input_enc);
    
    for (int i = 0; i < MAX_INPUTS; i++) {
        ai->input_layer.neurons[i].activation = input_enc[i];
    }
    
    ai_forward(ai);
    
    float out_acts[MAX_OUTPUTS];
    for (int i = 0; i < MAX_OUTPUTS; i++) out_acts[i] = ai->output_layer.neurons[i].activation;
    int out_len = ai_decode_output(ai, out_acts, response, 127);
    response[out_len] = '\0';
    
    if (response[0] == '\0') {
        snprintf(response, 127, "processing %d", ai->training_iterations);
    }
    
    return response;
}

void ai_run(void* state) {
    AIState* ai = (AIState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;
    
    ai->training_iterations++;
    
    KnowledgeState* k = knowledge_module_state();
    LanguageState* lang = language_module_state();
    
    if (lang && lang->token_count > 0) {
        char input_buf[128] = {0};
        size_t remaining = sizeof(input_buf) - 1;
        for (int i = 0; i < lang->token_count && i < 10; i++) {
            size_t tlen = strlen(lang->tokens[i]);
            if (tlen + 1 > remaining) break;
            memcpy(input_buf + strlen(input_buf), lang->tokens[i], tlen);
            input_buf[strlen(input_buf)] = ' ';
            remaining -= tlen + 1;
        }
        size_t len = strlen(input_buf);
        if (len > 0 && input_buf[len - 1] == ' ') input_buf[len - 1] = '\0';
        
        ai_observe(ai, input_buf);
        ai_train_on_io(ai, input_buf, lang->sentence);
        
        const char* thought = ai_think(ai, input_buf);
        if (thought && strlen(thought) > 0) {
            ai_add_concept(ai, thought);
        }
    }
    
    if (AUTO_LEARN_ENABLED && ai->training_iterations % 10 == 0) {
        int learned = ai_learn_auto(ai);
        if (learned > 0) {
            emit_action(ctx, 1, learned * 0.2f, 5);
        }
    }
    
    ai_forward(ai);
    
    float target[MAX_OUTPUTS] = {0.5f, 0.5f, 0.5f, 0.5f};
    if (k) {
        target[0] = (float)k->fact_count / (float)MAX_FACTS;
        target[1] = ai->confidence;
        target[2] = ai->curiosity;
        target[3] = 1.0f - ai->total_error;
    }
    ai_backward(ai, target);
    
    if (ai->training_iterations % 100 == 0) {
        ai_adapt_learning_rate(ai);
    }
    
    if (ai->training_iterations % 500 == 0) {
        ai_self_improve(ai);
    }
    
    if (ai->training_iterations % 1000 == 0 && ai->total_error > 0.1f) {
        emit_action(ctx, 1, 0.5f, 10);
    }
    
    float performance = 1.0f - (ai->total_error / 10.0f);
    if (performance > 0.8f) {
        emit_action(ctx, 1, 0.3f, 10);
    }
}

void ai_cleanup(void* state) {
    AIState* ai = (AIState*)state;
    printf("[AI] Trained for %d iterations, final error: %.4f\n",
           ai->training_iterations, ai->total_error);
}

AIState* ai_module_state(void) {
    return &ai_state;
}

void ai_remember(AIState* ai, const char* key, const char* value) {
    if (!ai || !key || !value) return;
    if (ai->memory_count >= MAX_MEMORY) return;
    
    for (int i = 0; i < ai->memory_count; i++) {
        if (strcmp(ai->memories[i].key, key) == 0) {
            strncpy(ai->memories[i].value, value, 255);
            ai->memories[i].strength = 1.0f;
            return;
        }
    }
    
    strncpy(ai->memories[ai->memory_count].key, key, 63);
    ai->memories[ai->memory_count].key[63] = '\0';
    strncpy(ai->memories[ai->memory_count].value, value, 255);
    ai->memories[ai->memory_count].value[255] = '\0';
    ai->memories[ai->memory_count].strength = 1.0f;
    ai->memory_count++;
}

const char* ai_recall(AIState* ai, const char* key) {
    if (!ai || !key) return NULL;
    
    float best_strength = 0.0f;
    static char best_value[256];
    best_value[0] = '\0';
    
    for (int i = 0; i < ai->memory_count; i++) {
        if (strcmp(ai->memories[i].key, key) == 0) {
            if (ai->memories[i].strength > best_strength) {
                best_strength = ai->memories[i].strength;
                strncpy(best_value, ai->memories[i].value, 255);
                best_value[255] = '\0';
            }
        }
    }
    
    return best_value[0] ? best_value : NULL;
}

void ai_add_concept(AIState* ai, const char* concept) {
    if (!ai || !concept || ai->concept_count >= MAX_CONCEPTS) return;
    
    for (int i = 0; i < ai->concept_count; i++) {
        if (strcmp(ai->concepts[i].concept, concept) == 0) {
            ai->concepts[i].strength = 1.0f;
            return;
        }
    }
    
    strncpy(ai->concepts[ai->concept_count].concept, concept, 63);
    ai->concepts[ai->concept_count].concept[63] = '\0';
    ai->concepts[ai->concept_count].strength = 1.0f;
    ai->concepts[ai->concept_count].usage_count = 0;
    ai->concepts[ai->concept_count].last_used = time(NULL);
    ai->concept_count++;
}

void ai_use_concept(AIState* ai, const char* concept) {
    if (!ai || !concept) return;
    
    for (int i = 0; i < ai->concept_count; i++) {
        if (strcmp(ai->concepts[i].concept, concept) == 0) {
            ai->concepts[i].usage_count++;
            ai->concepts[i].last_used = time(NULL);
            ai->concepts[i].strength = 1.0f;
            return;
        }
    }
    
    ai_add_concept(ai, concept);
}

void ai_adapt_learning_rate(AIState* ai) {
    if (!ai || ai->training_iterations < 10) return;
    
    float improvement = ai->hidden_layer.neurons[0].prev_error - ai->total_error;
    
    for (int i = 0; i < MAX_HIDDEN; i++) {
        float current_lr = ai->hidden_layer.neurons[i].learning_rate;
        if (improvement > 0) {
            ai->hidden_layer.neurons[i].learning_rate = current_lr * 1.1f;
        } else {
            ai->hidden_layer.neurons[i].learning_rate = current_lr * 0.9f;
        }
        if (ai->hidden_layer.neurons[i].learning_rate < 0.01f) {
            ai->hidden_layer.neurons[i].learning_rate = 0.01f;
        }
        if (ai->hidden_layer.neurons[i].learning_rate > 1.0f) {
            ai->hidden_layer.neurons[i].learning_rate = 1.0f;
        }
    }
    
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        float current_lr = ai->output_layer.neurons[i].learning_rate;
        if (improvement > 0) {
            ai->output_layer.neurons[i].learning_rate = current_lr * 1.1f;
        } else {
            ai->output_layer.neurons[i].learning_rate = current_lr * 0.9f;
        }
        if (ai->output_layer.neurons[i].learning_rate < 0.01f) {
            ai->output_layer.neurons[i].learning_rate = 0.01f;
        }
        if (ai->output_layer.neurons[i].learning_rate > 1.0f) {
            ai->output_layer.neurons[i].learning_rate = 1.0f;
        }
    }
    
    for (int i = 0; i < MAX_HIDDEN; i++) {
        ai->hidden_layer.neurons[i].prev_error = ai->total_error;
    }
}

void ai_self_improve(AIState* ai) {
    if (!ai || ai->improvement_count >= MAX_IMPROVEMENTS) return;
    
    if (ai->curiosity < 1.0f) {
        ai->curiosity += 0.01f;
    }
    
    if (ai->total_error < 1.0f) {
        if (ai->confidence < 1.0f) {
            ai->confidence += 0.02f;
        }
    } else {
        if (ai->confidence > 0.1f) {
            ai->confidence -= 0.01f;
        }
    }
    
    if (ai->training_iterations % 1000 == 0 && ai->training_iterations > 0) {
        float avg_lr = 0.0f;
        for (int i = 0; i < MAX_HIDDEN; i++) {
            avg_lr += ai->hidden_layer.neurons[i].learning_rate;
        }
        avg_lr /= MAX_HIDDEN;
        
        char imp[128];
        snprintf(imp, 128, "avg_lr=%.3f,error=%.4f,conf=%.2f", 
                 avg_lr, ai->total_error, ai->confidence);
        
        safe_strcpy(ai->improvements[ai->improvement_count].improvement, imp,
                    sizeof(ai->improvements[ai->improvement_count].improvement));
        ai->improvements[ai->improvement_count].impact = 1.0f - ai->total_error;
        ai->improvements[ai->improvement_count].timestamp = time(NULL);
        ai->improvement_count++;
        
        for (int i = 0; i < MAX_HIDDEN; i++) {
            ai->hidden_layer.neurons[i].learning_rate = 0.1f;
        }
        for (int i = 0; i < MAX_OUTPUTS; i++) {
            ai->output_layer.neurons[i].learning_rate = 0.1f;
        }
    }
}

Module* ai_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ai", &ai_state, ai_init, ai_run, ai_cleanup);
    }
    return &m;
}
