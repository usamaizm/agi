#include "ai.h"
#include "memory_safety.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define HYPOTHESIS_COUNT 8
#define PATTERN_WINDOW 16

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

static int ai_field(const char* field, size_t size, int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int ai_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

static int ai_counts_valid(const AIState* ai) {
    return ai &&
           ai->input_layer.neuron_count >= 0 &&
           ai->input_layer.neuron_count <= MAX_INPUTS &&
           ai->hidden_layer.neuron_count >= 0 &&
           ai->hidden_layer.neuron_count <= MAX_HIDDEN &&
           ai->output_layer.neuron_count >= 0 &&
           ai->output_layer.neuron_count <= MAX_OUTPUTS &&
           ai->training_iterations >= 0 &&
           isfinite(ai->total_error) && ai->total_error >= 0.0f &&
           ai->memory_count >= 0 && ai->memory_count <= MAX_MEMORY &&
           ai->concept_count >= 0 &&
           ai->concept_count <= MAX_CONCEPTS &&
           ai->improvement_count >= 0 &&
           ai->improvement_count <= MAX_IMPROVEMENTS &&
           ai_unit(ai->curiosity) && ai_unit(ai->confidence) &&
           ai->last_self_check >= 0;
}

static int ai_neurons_finite(const AIState* ai) {
    for (int i = 0; i < ai->input_layer.neuron_count; i++) {
        const Neuron* n = &ai->input_layer.neurons[i];
        if (!isfinite(n->bias) || !isfinite(n->activation) ||
            !isfinite(n->learning_rate) || n->learning_rate <= 0.0f) {
            return 0;
        }
        for (int j = 0; j < MAX_HIDDEN; j++) {
            if (!isfinite(n->hidden_weights[j])) return 0;
        }
    }
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        const Neuron* n = &ai->hidden_layer.neurons[i];
        if (!isfinite(n->bias) || !isfinite(n->activation) ||
            !isfinite(n->learning_rate) || n->learning_rate <= 0.0f) {
            return 0;
        }
        for (int j = 0; j < MAX_INPUTS; j++) {
            if (!isfinite(n->weights[j])) return 0;
        }
    }
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        const Neuron* n = &ai->output_layer.neurons[i];
        if (!isfinite(n->bias) || !isfinite(n->activation) ||
            !isfinite(n->learning_rate) || n->learning_rate <= 0.0f) {
            return 0;
        }
        for (int j = 0; j < MAX_HIDDEN; j++) {
            if (!isfinite(n->hidden_weights[j])) return 0;
        }
    }
    return 1;
}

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
    if (!ai) return;
    memset(ai, 0, sizeof(*ai));
    ai->input_layer.neuron_count = MAX_INPUTS;
    ai->hidden_layer.neuron_count = MAX_HIDDEN;
    ai->output_layer.neuron_count = MAX_OUTPUTS;
    /* Weights/biases stay zero: no rand() initialization
     * fabricates a trained network. The declared learning
     * rate and the neutral curiosity/confidence/total_error
     * seeds are preserved exactly — emotion and identity
     * read total_error/confidence on every tick. */
    for (int i = 0; i < MAX_INPUTS; i++) {
        ai->input_layer.neurons[i].learning_rate = 0.1f;
    }
    for (int i = 0; i < MAX_HIDDEN; i++) {
        ai->hidden_layer.neurons[i].learning_rate = 0.1f;
    }
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        ai->output_layer.neurons[i].learning_rate = 0.1f;
    }
    ai->curiosity = 0.5f;
    ai->confidence = 0.5f;
    memset(obs_buffer, 0, sizeof(obs_buffer));
    memset(hypotheses, 0, sizeof(hypotheses));
    memset(associations, 0, sizeof(associations));
    obs_head = 0;
    hyp_count = 0;
    assoc_count = 0;
    last_learn_time = 0;
}

void ai_observe(AIState* ai, const char* observation) {
    if (!ai_counts_valid(ai) || !observation ||
        observation[0] == '\0' ||
        strlen(observation) >= sizeof(obs_buffer[0].observation)) {
        return;
    }
    memset(&obs_buffer[obs_head], 0, sizeof(obs_buffer[obs_head]));
    safe_strcpy(obs_buffer[obs_head].observation, observation,
                sizeof(obs_buffer[obs_head].observation));
    obs_buffer[obs_head].timestamp = time(NULL);
    size_t len = strlen(observation);
    for (size_t i = 0; i < 8 && i < len; i++) {
        obs_buffer[obs_head].encoding[i] =
            (float)(unsigned char)observation[i] / 128.0f;
    }
    obs_head = (obs_head + 1) % PATTERN_WINDOW;
    if (strcmp(observation, "teach:") != 0 && len > 2) {
        ai_form_hypothesis(ai, observation);
    }
}

void ai_form_hypothesis(AIState* ai, const char* new_obs) {
    if (!ai_counts_valid(ai) || !new_obs || new_obs[0] == '\0' ||
        strlen(new_obs) >= 128 || hyp_count >= HYPOTHESIS_COUNT ||
        hyp_count < 0 || assoc_count < 0 || assoc_count > 64) {
        return;
    }
    int pcount = 0;
    for (int i = 0; i < PATTERN_WINDOW; i++) {
        if (obs_buffer[i].observation[0] != '\0') pcount++;
    }
    if (pcount < 3) return;

    char tokens[4][32] = {{0}};
    int tcount = 0;
    char buf[128];
    safe_strcpy(buf, new_obs, sizeof(buf));
    char* tok = strtok(buf, " ");
    while (tok) {
        /* Extra or oversize tokens reject instead of
         * truncating or silently dropping. */
        if (tcount >= 4 || strlen(tok) >= sizeof(tokens[0])) return;
        safe_strcpy(tokens[tcount], tok, sizeof(tokens[tcount]));
        tcount++;
        tok = strtok(NULL, " ");
    }
    if (tcount < 2) return;

    for (int i = 0; i < assoc_count; i++) {
        if (strcmp(associations[i].antecedent, tokens[0]) == 0) {
            if (strcmp(associations[i].consequent, tokens[1]) != 0) {
                return;
            }
            associations[i].count++;
            associations[i].probability =
                (float)associations[i].count /
                (float)(associations[i].count + 2);
            return;
        }
    }
    if (assoc_count >= 64) return;
    char pattern[64];
    if (snprintf(pattern, sizeof(pattern), "%s -> ?", tokens[0]) >=
        (int)sizeof(pattern)) {
        return;
    }
    for (int i = 0; i < hyp_count; i++) {
        if (strcmp(hypotheses[i].pattern, pattern) == 0) return;
    }
    memset(&associations[assoc_count], 0,
           sizeof(associations[assoc_count]));
    safe_strcpy(associations[assoc_count].antecedent, tokens[0],
                sizeof(associations[assoc_count].antecedent));
    safe_strcpy(associations[assoc_count].consequent, tokens[1],
                sizeof(associations[assoc_count].consequent));
    associations[assoc_count].probability = 0.5f;
    associations[assoc_count].count = 1;
    assoc_count++;

    memset(&hypotheses[hyp_count], 0, sizeof(hypotheses[hyp_count]));
    safe_strcpy(hypotheses[hyp_count].pattern, pattern, sizeof(hypotheses[hyp_count].pattern));
    hypotheses[hyp_count].confidence = 0.3f;
    hypotheses[hyp_count].support = pcount;
    hypotheses[hyp_count].created = time(NULL);
    hyp_count++;
    last_learn_time = time(NULL);
}

const char* ai_predict(AIState* ai, const char* antecedent) {
    if (!ai_counts_valid(ai) || !antecedent ||
        antecedent[0] == '\0' || assoc_count < 0 ||
        assoc_count > 64) {
        return NULL;
    }
    static char prediction[64];
    prediction[0] = '\0';
    float best_prob = 0.0f;
    int best_idx = -1;
    for (int i = 0; i < assoc_count; i++) {
        /* Exact antecedent only: an 8-byte prefix match
         * fabricated predictions for other antecedents. */
        if (strcmp(associations[i].antecedent, antecedent) == 0 &&
            isfinite(associations[i].probability) &&
            associations[i].probability > best_prob) {
            best_prob = associations[i].probability;
            best_idx = i;
        }
    }
    if (best_idx >= 0 && associations[best_idx].consequent[0] != '\0') {
        if (snprintf(prediction, sizeof(prediction), "%s (%.0f%%)",
                     associations[best_idx].consequent,
                     (double)(best_prob * 100.0f)) >=
            (int)sizeof(prediction)) {
            return NULL;
        }
        return prediction;
    }
    return NULL;
}

void ai_verify_hypothesis(AIState* ai, const char* antecedent,
                          const char* consequent) {
    if (!ai_counts_valid(ai) || !antecedent ||
        antecedent[0] == '\0' || !consequent ||
        consequent[0] == '\0' ||
        strlen(consequent) >= sizeof(associations[0].consequent) ||
        assoc_count < 0 || assoc_count > 64) {
        return;
    }
    for (int i = 0; i < assoc_count; i++) {
        if (strcmp(associations[i].antecedent, antecedent) == 0) {
            if (strcmp(associations[i].consequent, consequent) == 0) {
                associations[i].probability = 1.0f;
                associations[i].count += 3;
            } else {
                associations[i].probability *= 0.5f;
                associations[i].count = 1;
                memset(associations[i].consequent, 0,
                       sizeof(associations[i].consequent));
                safe_strcpy(associations[i].consequent, consequent,
                            sizeof(associations[i].consequent));
            }
            return;
        }
    }
}

int ai_learn_auto(AIState* ai) {
    if (!ai_counts_valid(ai) || assoc_count < 0 || assoc_count > 64 ||
        hyp_count < 0 || hyp_count > HYPOTHESIS_COUNT) {
        return 0;
    }
    int learned = 0;
    if (obs_head < 2) return 0;
    for (int i = 0; i < assoc_count; i++) {
        if (!ai_unit(associations[i].probability)) continue;
        if (associations[i].probability < 0.9f &&
            associations[i].count > 1) {
            associations[i].probability += 0.05f;
            if (associations[i].probability > 1.0f) {
                associations[i].probability = 1.0f;
            }
            if (associations[i].probability > 0.5f) learned++;
        }
    }
    for (int i = 0; i < hyp_count; i++) {
        if (!ai_unit(hypotheses[i].confidence)) continue;
        if (hypotheses[i].confidence < 0.8f &&
            hypotheses[i].support > 3) {
            hypotheses[i].confidence += 0.02f;
            if (hypotheses[i].confidence > 0.8f) {
                hypotheses[i].confidence = 0.8f;
            }
            learned++;
        }
    }
    if (last_learn_time > 0 && time(NULL) - last_learn_time > 60) {
        learned += ai_learn_auto_recurse(ai);
    }
    return learned;
}

int ai_learn_auto_recurse(AIState* ai) {
    if (!ai_counts_valid(ai) || assoc_count < 0 || assoc_count > 64 ||
        hyp_count < 0 || hyp_count > HYPOTHESIS_COUNT) {
        return 0;
    }
    int learned = 0;
    for (int i = 0; i < assoc_count; i++) {
        for (int j = 0; j < assoc_count; j++) {
            if (i == j) continue;
            if (strcmp(associations[i].consequent,
                       associations[j].antecedent) == 0 &&
                ai_unit(associations[i].probability) &&
                ai_unit(associations[j].probability) &&
                associations[i].probability > 0.6f &&
                associations[j].probability > 0.6f) {
                char transit[sizeof(associations[0].antecedent) +
                             sizeof(associations[0].consequent) + 4];
                if (snprintf(transit, sizeof(transit), "%s -> %s",
                             associations[i].antecedent,
                             associations[j].consequent) >=
                    (int)sizeof(transit)) {
                    continue;
                }
                int exists = 0;
                for (int k = 0; k < hyp_count; k++) {
                    if (strcmp(hypotheses[k].pattern, transit) == 0) {
                        exists = 1;
                        if (ai_unit(hypotheses[k].confidence)) {
                            hypotheses[k].confidence += 0.1f;
                            if (hypotheses[k].confidence > 0.9f) {
                                hypotheses[k].confidence = 0.9f;
                            }
                        }
                        break;
                    }
                }
                if (!exists && hyp_count < HYPOTHESIS_COUNT &&
                    strlen(transit) <
                        sizeof(hypotheses[0].pattern)) {
                    memset(&hypotheses[hyp_count], 0,
                           sizeof(hypotheses[hyp_count]));
                    safe_strcpy(hypotheses[hyp_count].pattern, transit,
                                sizeof(hypotheses[hyp_count].pattern));
                    hypotheses[hyp_count].confidence =
                        associations[i].probability *
                        associations[j].probability;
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
    if (!ai_counts_valid(ai) || !ai_neurons_finite(ai)) return;
    float hidden[MAX_HIDDEN] = {0};
    float output[MAX_OUTPUTS] = {0};
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        float sum = ai->hidden_layer.neurons[i].bias;
        for (int j = 0; j < ai->input_layer.neuron_count; j++) {
            sum += ai->input_layer.neurons[j].activation *
                   ai->hidden_layer.neurons[i].weights[j];
        }
        if (!isfinite(sum)) return;
        hidden[i] = ai_sigmoid(sum);
    }
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        float sum = ai->output_layer.neurons[i].bias;
        for (int j = 0; j < ai->hidden_layer.neuron_count; j++) {
            sum += hidden[j] *
                   ai->output_layer.neurons[i].hidden_weights[j];
        }
        if (!isfinite(sum)) return;
        output[i] = ai_sigmoid(sum);
    }
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        ai->hidden_layer.neurons[i].activation = hidden[i];
    }
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        ai->output_layer.neurons[i].activation = output[i];
    }
}

void ai_backward(AIState* ai, float* target) {
    if (!ai_counts_valid(ai) || !target ||
        !ai_neurons_finite(ai)) {
        return;
    }
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        if (!isfinite(target[i])) return;
    }
    float out_grad[MAX_OUTPUTS] = {0};
    float hid_grad[MAX_HIDDEN] = {0};
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        float error =
            target[i] - ai->output_layer.neurons[i].activation;
        out_grad[i] = error * ai_sigmoid_derivative(
                                  ai->output_layer.neurons[i]
                                      .activation);
        if (!isfinite(out_grad[i])) return;
    }
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        float error = 0.0f;
        for (int j = 0; j < ai->output_layer.neuron_count; j++) {
            error += out_grad[j] *
                     ai->output_layer.neurons[j].hidden_weights[i];
        }
        hid_grad[i] = error * ai_sigmoid_derivative(
                                  ai->hidden_layer.neurons[i]
                                      .activation);
        if (!isfinite(hid_grad[i])) return;
    }
    float total_error = 0.0f;
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        float diff =
            target[i] - ai->output_layer.neurons[i].activation;
        total_error += diff * diff;
    }
    if (!isfinite(total_error)) return;
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        ai->output_layer.neurons[i].gradient = out_grad[i];
        for (int j = 0; j < ai->hidden_layer.neuron_count; j++) {
            ai->output_layer.neurons[i].hidden_weights[j] +=
                out_grad[i] *
                ai->hidden_layer.neurons[j].activation *
                ai->output_layer.neurons[i].learning_rate;
        }
    }
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        ai->hidden_layer.neurons[i].gradient = hid_grad[i];
        for (int j = 0; j < ai->input_layer.neuron_count; j++) {
            ai->hidden_layer.neurons[i].weights[j] +=
                hid_grad[i] *
                ai->input_layer.neurons[j].activation *
                ai->hidden_layer.neurons[i].learning_rate;
        }
    }
    ai->total_error = total_error;
}

void ai_encode_input(AIState* ai, const char* text, float* output) {
    if (!ai || !text || !output) return;
    size_t len = strlen(text);
    for (int i = 0; i < MAX_INPUTS; i++) output[i] = 0.0f;
    for (size_t i = 0; i < len && i < MAX_INPUTS; i++) {
        output[i] = (float)(unsigned char)text[i] / 128.0f;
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

int ai_decode_output(AIState* ai, float* output, char* text,
                     int max_len) {
    if (!ai || !output || !text || max_len <= 0) return 0;
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        if (!ai_unit(output[i])) {
            text[0] = '\0';
            return 0;
        }
    }
    int count = 0;
    text[0] = '\0';
    for (int i = 0; i < MAX_OUTPUTS && count < max_len - 1; i++) {
        if (output[i] > 0.5f) {
            text[count++] = (char)(output[i] * 26 + 'a');
        }
    }
    text[count] = '\0';
    return count;
}

void ai_train_on_io(AIState* ai, const char* input_text,
                    const char* target_text) {
    if (!ai_counts_valid(ai) || !input_text ||
        input_text[0] == '\0' || !target_text ||
        target_text[0] == '\0' ||
        ai->input_layer.neuron_count != MAX_INPUTS ||
        ai->output_layer.neuron_count != MAX_OUTPUTS) {
        return;
    }
    float input_enc[MAX_INPUTS] = {0};
    float target_enc[MAX_OUTPUTS] = {0};
    ai_encode_input(ai, input_text, input_enc);
    size_t tlen = strlen(target_text);
    for (size_t i = 0; i < MAX_OUTPUTS && i < tlen; i++) {
        target_enc[i] =
            (float)(unsigned char)target_text[i] / 128.0f;
    }
    for (int i = 0; i < MAX_INPUTS; i++) {
        ai->input_layer.neurons[i].activation = input_enc[i];
    }
    ai_forward(ai);
    ai_backward(ai, target_enc);
}

const char* ai_think(AIState* ai, const char* input_text) {
    if (!ai_counts_valid(ai) || !input_text ||
        input_text[0] == '\0' ||
        ai->input_layer.neuron_count != MAX_INPUTS ||
        ai->output_layer.neuron_count != MAX_OUTPUTS) {
        return NULL;
    }
    static char response[128];
    float input_enc[MAX_INPUTS] = {0};
    ai_encode_input(ai, input_text, input_enc);
    for (int i = 0; i < MAX_INPUTS; i++) {
        ai->input_layer.neurons[i].activation = input_enc[i];
    }
    ai_forward(ai);
    float out_acts[MAX_OUTPUTS];
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        out_acts[i] = ai->output_layer.neurons[i].activation;
    }
    int out_len = ai_decode_output(ai, out_acts, response,
                                   (int)sizeof(response));
    response[out_len] = '\0';
    /* No fabricated "processing N" fallback: an empty
     * decode stays empty. */
    return response;
}

void ai_run(void* state) {
    /* No tick training: the loop previously trained against
     * fabricated targets derived from other modules' totals
     * and drifted curiosity/confidence. Training, observing,
     * and self-improvement are explicit caller actions. */
    (void)state;
}

void ai_cleanup(void* state) {
    ai_init(state);
}

void ai_remember(AIState* ai, const char* key, const char* value) {
    if (!ai_counts_valid(ai) || !key || key[0] == '\0' ||
        strlen(key) >= sizeof(ai->memories[0].key) ||
        !value || value[0] == '\0' ||
        strlen(value) >= sizeof(ai->memories[0].value)) {
        return;
    }
    for (int i = 0; i < ai->memory_count; i++) {
        if (strcmp(ai->memories[i].key, key) == 0) {
            memset(ai->memories[i].value, 0,
                   sizeof(ai->memories[i].value));
            safe_strcpy(ai->memories[i].value, value, sizeof(ai->memories[i].value));
            ai->memories[i].strength = 1.0f;
            return;
        }
    }
    if (ai->memory_count >= MAX_MEMORY) return;
    memset(&ai->memories[ai->memory_count], 0,
           sizeof(ai->memories[ai->memory_count]));
    safe_strcpy(ai->memories[ai->memory_count].key, key,
                sizeof(ai->memories[ai->memory_count].key));
    safe_strcpy(ai->memories[ai->memory_count].value, value,
                sizeof(ai->memories[ai->memory_count].value));
    ai->memories[ai->memory_count].strength = 1.0f;
    ai->memory_count++;
}

const char* ai_recall(AIState* ai, const char* key) {
    if (!ai_counts_valid(ai) || !key || key[0] == '\0') return NULL;
    float best_strength = 0.0f;
    static char best_value[256];
    best_value[0] = '\0';
    for (int i = 0; i < ai->memory_count; i++) {
        if (strcmp(ai->memories[i].key, key) == 0 &&
            ai_unit(ai->memories[i].strength) &&
            ai->memories[i].strength > best_strength &&
            ai_field(ai->memories[i].value,
                     sizeof(ai->memories[i].value), 0)) {
            best_strength = ai->memories[i].strength;
            memset(best_value, 0, sizeof(best_value));
            safe_strcpy(best_value, ai->memories[i].value, sizeof(best_value));
        }
    }
    return best_value[0] ? best_value : NULL;
}

void ai_add_concept(AIState* ai, const char* concept) {
    if (!ai_counts_valid(ai) || !concept || concept[0] == '\0' ||
        strlen(concept) >= sizeof(ai->concepts[0].concept)) {
        return;
    }
    for (int i = 0; i < ai->concept_count; i++) {
        if (strcmp(ai->concepts[i].concept, concept) == 0) {
            ai->concepts[i].strength = 1.0f;
            return;
        }
    }
    if (ai->concept_count >= MAX_CONCEPTS) return;
    memset(&ai->concepts[ai->concept_count], 0,
           sizeof(ai->concepts[ai->concept_count]));
    safe_strcpy(ai->concepts[ai->concept_count].concept, concept,
                sizeof(ai->concepts[ai->concept_count].concept));
    ai->concepts[ai->concept_count].strength = 1.0f;
    ai->concepts[ai->concept_count].usage_count = 0;
    ai->concepts[ai->concept_count].last_used = time(NULL);
    ai->concept_count++;
}

void ai_use_concept(AIState* ai, const char* concept) {
    if (!ai_counts_valid(ai) || !concept || concept[0] == '\0' ||
        strlen(concept) >= sizeof(ai->concepts[0].concept)) {
        return;
    }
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
    if (!ai_counts_valid(ai) || ai->training_iterations < 10 ||
        !ai_neurons_finite(ai) ||
        !isfinite(ai->hidden_layer.neurons[0].prev_error)) {
        return;
    }
    float improvement =
        ai->hidden_layer.neurons[0].prev_error - ai->total_error;
    if (!isfinite(improvement)) return;
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        float lr = ai->hidden_layer.neurons[i].learning_rate *
                   (improvement > 0 ? 1.1f : 0.9f);
        if (lr < 0.01f) lr = 0.01f;
        if (lr > 1.0f) lr = 1.0f;
        ai->hidden_layer.neurons[i].learning_rate = lr;
    }
    for (int i = 0; i < ai->output_layer.neuron_count; i++) {
        float lr = ai->output_layer.neurons[i].learning_rate *
                   (improvement > 0 ? 1.1f : 0.9f);
        if (lr < 0.01f) lr = 0.01f;
        if (lr > 1.0f) lr = 1.0f;
        ai->output_layer.neurons[i].learning_rate = lr;
    }
    for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
        ai->hidden_layer.neurons[i].prev_error = ai->total_error;
    }
}

void ai_self_improve(AIState* ai) {
    if (!ai_counts_valid(ai)) return;
    if (ai->curiosity < 1.0f) ai->curiosity += 0.01f;
    if (ai->curiosity > 1.0f) ai->curiosity = 1.0f;
    if (ai->total_error < 1.0f) {
        if (ai->confidence < 1.0f) ai->confidence += 0.02f;
        if (ai->confidence > 1.0f) ai->confidence = 1.0f;
    } else {
        if (ai->confidence > 0.1f) ai->confidence -= 0.01f;
        if (ai->confidence < 0.0f) ai->confidence = 0.0f;
    }
    if (ai->training_iterations % 1000 == 0 &&
        ai->training_iterations > 0 &&
        ai->improvement_count < MAX_IMPROVEMENTS &&
        ai->hidden_layer.neuron_count > 0) {
        float avg_lr = 0.0f;
        for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
            if (!isfinite(ai->hidden_layer.neurons[i]
                              .learning_rate)) {
                return;
            }
            avg_lr += ai->hidden_layer.neurons[i].learning_rate;
        }
        avg_lr /= (float)ai->hidden_layer.neuron_count;
        char imp[128];
        if (snprintf(imp, sizeof(imp),
                     "avg_lr=%.3f,error=%.4f,conf=%.2f",
                     (double)avg_lr, (double)ai->total_error,
                     (double)ai->confidence) >= (int)sizeof(imp)) {
            return;
        }
        memset(&ai->improvements[ai->improvement_count], 0,
               sizeof(ai->improvements[ai->improvement_count]));
        safe_strcpy(ai->improvements[ai->improvement_count].improvement, imp,
                    sizeof(ai->improvements[ai->improvement_count].improvement));
        ai->improvements[ai->improvement_count].impact =
            1.0f - ai->total_error;
        ai->improvements[ai->improvement_count].timestamp =
            time(NULL);
        ai->improvement_count++;
        for (int i = 0; i < ai->hidden_layer.neuron_count; i++) {
            ai->hidden_layer.neurons[i].learning_rate = 0.1f;
        }
        for (int i = 0; i < ai->output_layer.neuron_count; i++) {
            ai->output_layer.neurons[i].learning_rate = 0.1f;
        }
    }
}

static int ai_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(AiCmdMsg)) return -1;
    AiCmdMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != AI_CMD_MAGIC ||
        !ai_field(cmd.key, sizeof(cmd.key), 0) ||
        !ai_counts_valid(&ai_state)) return -1;
    if (cmd.op == AI_CMD_REMEMBER) {
        if (!ai_field(cmd.value, sizeof(cmd.value), 0)) return -1;
        int before = ai_state.memory_count;
        ai_remember(&ai_state, cmd.key, cmd.value);
        const char* got = ai_recall(&ai_state, cmd.key);
        return got && strcmp(got, cmd.value) == 0 &&
               ai_state.memory_count >= before ? 0 : -1;
    }
    if (!ai_field(cmd.value, sizeof(cmd.value), 1) ||
        cmd.value[0] != '\0') return -1;
    if (cmd.op == AI_CMD_RECALL)
        return ai_recall(&ai_state, cmd.key) ? 0 : -1;
    int idx = -1;
    for (int i = 0; i < ai_state.concept_count; i++)
        if (strcmp(ai_state.concepts[i].concept, cmd.key) == 0) idx = i;
    if (cmd.op == AI_CMD_ADD_CONCEPT) {
        if (idx >= 0 || ai_state.concept_count >= MAX_CONCEPTS)
            return -1;
        ai_add_concept(&ai_state, cmd.key);
        return ai_state.concept_count > 0 &&
               strcmp(ai_state.concepts[ai_state.concept_count - 1]
                          .concept, cmd.key) == 0 ? 0 : -1;
    }
    if (cmd.op != AI_CMD_USE_CONCEPT || idx < 0) return -1;
    int before = ai_state.concepts[idx].usage_count;
    ai_use_concept(&ai_state, cmd.key);
    return ai_state.concepts[idx].usage_count == before + 1 ? 0 : -1;
}

int ai_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return ai_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AIReportMsg)) {
        return -1;
    }
    AIReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.concept[0] == '\0';
    int new_concept_count =
        ai_state.concept_count + (totals_only ? 0 : 1);
    if (!ai_field(payload.concept, sizeof(payload.concept), 1) ||
        payload.training_iterations < 0 ||
        !isfinite(payload.total_error) || payload.total_error < 0.0f ||
        payload.memory_count != ai_state.memory_count ||
        payload.concept_count != new_concept_count ||
        payload.improvement_count != ai_state.improvement_count ||
        !ai_unit(payload.curiosity) ||
        !ai_unit(payload.confidence) ||
        payload.last_self_check < 0 ||
        !ai_counts_valid(&ai_state)) {
        return -1;
    }
    if (totals_only) {
        if (payload.strength != -1.0f || payload.usage_count != 0 ||
            payload.last_used != 0) {
            return -1;
        }
    } else {
        if (!ai_unit(payload.strength) || payload.usage_count < 0 ||
            payload.last_used < 0 ||
            ai_state.concept_count >= MAX_CONCEPTS) {
            return -1;
        }
        for (int i = 0; i < ai_state.concept_count; i++) {
            if (strcmp(ai_state.concepts[i].concept,
                       payload.concept) == 0) {
                return -1;
            }
        }
        memset(&ai_state.concepts[ai_state.concept_count], 0,
               sizeof(ai_state.concepts[ai_state.concept_count]));
        safe_strcpy(ai_state.concepts[ai_state.concept_count].concept, payload.concept,
                    sizeof(ai_state.concepts[ai_state.concept_count].concept));
        ai_state.concepts[ai_state.concept_count].strength =
            payload.strength;
        ai_state.concepts[ai_state.concept_count].usage_count =
            payload.usage_count;
        ai_state.concepts[ai_state.concept_count].last_used =
            (time_t)payload.last_used;
        ai_state.concept_count++;
    }
    ai_state.training_iterations = payload.training_iterations;
    ai_state.total_error = payload.total_error;
    ai_state.curiosity = payload.curiosity;
    ai_state.confidence = payload.confidence;
    ai_state.last_self_check = (time_t)payload.last_self_check;
    return 0;
}

AIState* ai_module_state(void) {
    return &ai_state;
}

Module* ai_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ai", &ai_state, ai_init, ai_run,
                      ai_cleanup);
    }
    return &m;
}
