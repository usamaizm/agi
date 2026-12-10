#include "learning.h"
#include "module.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <time.h>
#include <math.h>

static LearningState learning_state = {0};

void learning_init(void* state) {
    LearningState* l = (LearningState*)state;
    if (!l) return;
    l->exp_count = 0;
    l->exp_index = 0;
    l->pattern_count = 0;
    l->skill_count = 0;
    l->learning_rate = 0.1f;
    l->decay_rate = 0.01f;
    l->reinforcement_strength = 0.5f;
    l->total_learnings = 0;
    l->successful_learnings = 0;
    l->overall_accuracy = 0.0f;

    l->skills[l->skill_count].name[0] = '\0';
    printf("[Learning] Module initialized\n");
}

void learning_run(void* state) {
    /*
     * Learning is intentionally event-driven and explicit. A periodic module
     * tick must not reinterpret stored rewards as commands or silently alter
     * model state; callers use the validated learning APIs below.
     */
    (void)state;
}

void learning_cleanup(void* state) {
    LearningState* l = (LearningState*)state;
    if (l) {
        printf("[Learning] Experiences: %d, LearningPatterns: %d, Skills: %d\n",
               l->exp_count, l->pattern_count, l->skill_count);
        printf("[Learning] Total learnings: %d, Success rate: %.2f%%\n",
               l->total_learnings,
               l->total_learnings > 0 ? (l->successful_learnings * 100.0f / l->total_learnings) : 0);
    }
}

int learning_add_experience(LearningState* l, float* input, float* output, float reward) {
    if (!l || !input || !output || !isfinite(reward) ||
        reward < -1.0f || reward > 1.0f ||
        l->exp_count < 0 || l->exp_count > MAX_EXPERIENCES ||
        l->exp_index < 0 || l->exp_index >= MAX_EXPERIENCES ||
        l->total_learnings < 0 || l->total_learnings == INT_MAX ||
        l->successful_learnings < 0 ||
        l->successful_learnings > l->total_learnings) return -1;
    for (int i = 0; i < 8; i++) if (!isfinite(input[i])) return -1;
    for (int i = 0; i < 4; i++) if (!isfinite(output[i])) return -1;
    Experience* e = &l->experiences[
        l->exp_count < MAX_EXPERIENCES ? l->exp_count : l->exp_index];
    for (int i = 0; i < 8; i++) e->input[i] = input[i];
    for (int i = 0; i < 4; i++) e->output[i] = output[i];
    e->reward = reward;
    e->timestamp = time(NULL);
    e->usage_count = 0;

    if (l->exp_count < MAX_EXPERIENCES) l->exp_count++;
    l->exp_index = (l->exp_index + 1) % MAX_EXPERIENCES;

    l->total_learnings++;
    if (reward > 0.5f) l->successful_learnings++;

    l->overall_accuracy = (float)l->successful_learnings / (float)l->total_learnings;

    return 0;
}

int learning_recall(LearningState* l, float* input, float* output) {
    if (!l || !input || !output) return -1;
    if (l->exp_count == 0) return -1;

    int best_idx = -1;
    float best_similarity = -1.0f;

    for (int i = 0; i < l->exp_count; i++) {
        float sim = 0.0f;
        for (int j = 0; j < 8; j++) {
            sim += 1.0f - fabsf(l->experiences[i].input[j] - input[j]);
        }
        sim /= 8.0f;

        if (sim > best_similarity) {
            best_similarity = sim;
            best_idx = i;
        }
    }

    if (best_idx >= 0 && best_similarity > 0.5f) {
        for (int i = 0; i < 4; i++) {
            output[i] = l->experiences[best_idx].output[i];
        }
        l->experiences[best_idx].usage_count++;
        return 0;
    }

    return -1;
}

int learning_recall_best(LearningState* l, float* input, float* output) {
    if (!l || !input || !output) return -1;
    if (l->exp_count == 0) return -1;

    int best_idx = -1;
    float best_reward = -INFINITY;

    for (int i = 0; i < l->exp_count; i++) {
        if (l->experiences[i].reward > best_reward) {
            best_reward = l->experiences[i].reward;
            best_idx = i;
        }
    }

    if (best_idx >= 0) {
        for (int i = 0; i < 4; i++) {
            output[i] = l->experiences[best_idx].output[i];
        }
        return 0;
    }

    return -1;
}

int learning_add_pattern(LearningState* l, float* weights, float bias) {
    if (!l || !weights || !isfinite(bias) || bias < -1.0f || bias > 1.0f ||
        l->pattern_count < 0 || l->pattern_count >= MAX_PATTERNS) return -1;
    for (int i = 0; i < 8; i++)
        if (!isfinite(weights[i]) || weights[i] < -1.0f || weights[i] > 1.0f)
            return -1;

    LearningPattern* p = &l->patterns[l->pattern_count++];
    for (int i = 0; i < 8; i++) p->weights[i] = weights[i];
    p->bias = bias;
    p->accuracy = 0.5f;
    p->sample_count = 0;
    p->active = true;

    return 0;
}

int learning_recognize_pattern(LearningState* l, float* input) {
    if (!l || !input || l->pattern_count == 0) return -1;

    int best_pattern = -1;
    float best_activation = -1.0f;

    for (int i = 0; i < l->pattern_count; i++) {
        if (!l->patterns[i].active) continue;

        float activation = l->patterns[i].bias;
        for (int j = 0; j < 8; j++) {
            activation += l->patterns[i].weights[j] * input[j];
        }

        if (activation > best_activation) {
            best_activation = activation;
            best_pattern = i;
        }
    }

    return best_pattern;
}

static float clamp_pattern_parameter(double value) {
    if (value > 1.0) return 1.0f;
    if (value < -1.0) return -1.0f;
    return (float)value;
}

int learning_pattern_predict(const LearningState* l, int pattern_index,
                             const float input[8], float* probability) {
    if (!l || !input || !probability || l->pattern_count < 0 ||
        l->pattern_count > MAX_PATTERNS || pattern_index < 0 ||
        pattern_index >= l->pattern_count) return -1;
    const LearningPattern* p = &l->patterns[pattern_index];
    if (!p->active || !isfinite(p->bias) || p->bias < -1.0f ||
        p->bias > 1.0f) return -1;
    double activation = (double)p->bias;
    for (int i = 0; i < 8; i++) {
        if (!isfinite(input[i]) || !isfinite(p->weights[i]) ||
            p->weights[i] < -1.0f || p->weights[i] > 1.0f) return -1;
        activation += (double)p->weights[i] * (double)input[i];
    }
    if (!isfinite(activation)) return -1;
    double result;
    if (activation >= 40.0) result = 1.0;
    else if (activation <= -40.0) result = 0.0;
    else result = 1.0 / (1.0 + exp(-activation));
    *probability = (float)result;
    return 0;
}

int learning_train_pattern(LearningState* l, int pattern_index,
                           const float input[8], float target,
                           float learning_rate) {
    if (!l || !input || l->pattern_count < 0 ||
        l->pattern_count > MAX_PATTERNS || pattern_index < 0 ||
        pattern_index >= l->pattern_count ||
        !isfinite(target) || target < 0.0f || target > 1.0f ||
        !isfinite(learning_rate) || learning_rate <= 0.0f ||
        learning_rate > 0.25f) return -1;
    LearningPattern* p = &l->patterns[pattern_index];
    if (!p->active || !isfinite(p->bias) || p->bias < -1.0f ||
        p->bias > 1.0f || !isfinite(p->accuracy) || p->accuracy < 0.0f ||
        p->accuracy > 1.0f || p->sample_count < 0 ||
        p->sample_count == INT_MAX) return -1;

    double activation = (double)p->bias;
    for (int i = 0; i < 8; i++) {
        if (!isfinite(input[i]) || !isfinite(p->weights[i]) ||
            p->weights[i] < -1.0f || p->weights[i] > 1.0f) return -1;
        activation += (double)p->weights[i] * (double)input[i];
    }
    if (!isfinite(activation)) return -1;

    double probability;
    if (activation >= 40.0) probability = 1.0;
    else if (activation <= -40.0) probability = 0.0;
    else probability = 1.0 / (1.0 + exp(-activation));

    const double error = (double)target - probability;
    const double delta = (double)learning_rate * error;
    float updated[8];
    for (int i = 0; i < 8; i++) {
        updated[i] = clamp_pattern_parameter(
            (double)p->weights[i] + delta * (double)input[i]);
    }
    const float updated_bias =
        clamp_pattern_parameter((double)p->bias + delta);
    if (p->sample_count == 0) p->accuracy = 0.0f;
    const int correct = ((probability >= 0.5) == (target >= 0.5f));
    p->accuracy = (p->accuracy * (float)p->sample_count +
                   (correct ? 1.0f : 0.0f)) /
                  (float)(p->sample_count + 1);
    memcpy(p->weights, updated, sizeof(updated));
    p->bias = updated_bias;
    p->sample_count++;
    return 0;
}

int learning_checkpoint_pattern(const LearningState* l, int pattern_index,
                                LearningCheckpoint* checkpoint) {
    if (!l || !checkpoint || l->pattern_count < 0 ||
        l->pattern_count > MAX_PATTERNS || pattern_index < 0 ||
        pattern_index >= l->pattern_count) return -1;
    const LearningPattern* p = &l->patterns[pattern_index];
    if (!p->active || !isfinite(p->bias) || p->bias < -1.0f ||
        p->bias > 1.0f || !isfinite(p->accuracy) || p->accuracy < 0.0f ||
        p->accuracy > 1.0f || p->sample_count < 0) return -1;
    for (int i = 0; i < 8; i++)
        if (!isfinite(p->weights[i]) || p->weights[i] < -1.0f ||
            p->weights[i] > 1.0f) return -1;
    memcpy(checkpoint->weights, p->weights, sizeof(checkpoint->weights));
    checkpoint->bias = p->bias;
    checkpoint->accuracy = p->accuracy;
    checkpoint->sample_count = p->sample_count;
    checkpoint->pattern_index = pattern_index;
    checkpoint->valid = true;
    return 0;
}

int learning_restore_pattern(LearningState* l,
                             const LearningCheckpoint* checkpoint) {
    if (!l || !checkpoint || !checkpoint->valid ||
        l->pattern_count < 0 || l->pattern_count > MAX_PATTERNS ||
        checkpoint->pattern_index < 0 ||
        checkpoint->pattern_index >= l->pattern_count ||
        !isfinite(checkpoint->bias) || checkpoint->bias < -1.0f ||
        checkpoint->bias > 1.0f || !isfinite(checkpoint->accuracy) ||
        checkpoint->accuracy < 0.0f || checkpoint->accuracy > 1.0f ||
        checkpoint->sample_count < 0) return -1;
    for (int i = 0; i < 8; i++)
        if (!isfinite(checkpoint->weights[i]) ||
            checkpoint->weights[i] < -1.0f || checkpoint->weights[i] > 1.0f)
            return -1;
    LearningPattern* p = &l->patterns[checkpoint->pattern_index];
    if (!p->active) return -1;
    memcpy(p->weights, checkpoint->weights, sizeof(p->weights));
    p->bias = checkpoint->bias;
    p->accuracy = checkpoint->accuracy;
    p->sample_count = checkpoint->sample_count;
    return 0;
}

int learning_acquire_skill(LearningState* l, const char* name) {
    if (!l || !name || !name[0] ||
        strlen(name) >= sizeof(l->skills[0].name) ||
        l->skill_count < 0 || l->skill_count >= MAX_SKILLS) return -1;
    for (int i = 0; i < l->skill_count; i++)
        if (strcmp(l->skills[i].name, name) == 0) return -1;

    Skill* s = &l->skills[l->skill_count++];
    memcpy(s->name, name, strlen(name) + 1);
    s->proficiency = 0.1f;
    s->usage_count = 0;
    s->last_practiced = time(NULL);
    s->learned = false;

    printf("[Learning] Acquired skill: %s\n", name);
    return 0;
}

int learning_practice_skill(LearningState* l, const char* name) {
    if (!l || !name || !name[0] || l->skill_count < 0 ||
        l->skill_count > MAX_SKILLS) return -1;

    for (int i = 0; i < l->skill_count; i++) {
        if (strcmp(l->skills[i].name, name) == 0) {
            if (l->skills[i].usage_count == INT_MAX) return -1;
            /* Practice is recorded, not treated as evidence of mastery. */
            l->skills[i].usage_count++;
            l->skills[i].last_practiced = time(NULL);
            return 0;
        }
    }

    return -1;
}

float learning_get_skill_proficiency(LearningState* l, const char* name) {
    if (!l || !name || l->skill_count < 0 ||
        l->skill_count > MAX_SKILLS) return 0.0f;

    for (int i = 0; i < l->skill_count; i++) {
        if (strcmp(l->skills[i].name, name) == 0) {
            return l->skills[i].proficiency;
        }
    }

    return 0.0f;
}

LearningState* learning_module_state(void) {
    return &learning_state;
}

Module* learning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "learning", &learning_state, learning_init, learning_run, learning_cleanup);
    }
    return &m;
}