#include "learning.h"
#include "module.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

static LearningState learning_state = {0};

void learning_init(void* state) {
    LearningState* l = (LearningState*)state;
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
    LearningState* l = (LearningState*)state;
    SystemContext* ctx = agi_context();
    if (!l || !ctx) return;

    for (int i = 0; i < l->exp_count; i++) {
        l->experiences[i].reward *= (1.0f - l->decay_rate);
        if (l->experiences[i].reward < 0.01f) {
            for (int j = i; j < l->exp_count - 1; j++) {
                l->experiences[j] = l->experiences[j + 1];
            }
            l->exp_count--;
            i--;
        }
    }

    if (l->exp_count > 0) {
        float avg_reward = 0.0f;
        for (int i = 0; i < l->exp_count; i++) {
            avg_reward += l->experiences[i].reward;
        }
        avg_reward /= l->exp_count;

        if (avg_reward > 0.5f) {
            emit_action(ctx, 1, avg_reward * 0.2f, 10);
        } else if (avg_reward < 0.2f) {
            emit_action(ctx, 2, (0.2f - avg_reward) * 0.2f, 10);
        }
    }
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
    if (!l || !input || !output) return -1;
    if (l->exp_count >= MAX_EXPERIENCES) {
        l->exp_index = (l->exp_index + 1) % MAX_EXPERIENCES;
    }

    Experience* e = &l->experiences[l->exp_count < MAX_EXPERIENCES ? l->exp_count : l->exp_index];
    for (int i = 0; i < 8; i++) e->input[i] = input[i];
    for (int i = 0; i < 4; i++) e->output[i] = output[i];
    e->reward = reward;
    e->timestamp = time(NULL);
    e->usage_count = 0;

    if (l->exp_count < MAX_EXPERIENCES) l->exp_count++;
    l->exp_index = (l->exp_index + 1) % MAX_EXPERIENCES;

    l->total_learnings++;
    if (reward > 0.5f) l->successful_learnings++;

    l->overall_accuracy = (float)l->successful_learnings / (l->total_learnings + 1);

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
    float best_reward = -1.0f;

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
    if (!l || !weights || l->pattern_count >= MAX_PATTERNS) return -1;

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

int learning_acquire_skill(LearningState* l, const char* name) {
    if (!l || !name || l->skill_count >= MAX_SKILLS) return -1;

    Skill* s = &l->skills[l->skill_count++];
    strncpy(s->name, name, 23);
    s->name[23] = '\0';
    s->proficiency = 0.1f;
    s->usage_count = 0;
    s->last_practiced = time(NULL);
    s->learned = false;

    printf("[Learning] Acquired skill: %s\n", name);
    return 0;
}

int learning_practice_skill(LearningState* l, const char* name) {
    if (!l || !name) return -1;

    for (int i = 0; i < l->skill_count; i++) {
        if (strcmp(l->skills[i].name, name) == 0) {
            l->skills[i].usage_count++;
            l->skills[i].proficiency += l->learning_rate * (1.0f - l->skills[i].proficiency);
            l->skills[i].last_practiced = time(NULL);

            if (l->skills[i].proficiency > 0.8f) {
                l->skills[i].learned = true;
            }

            return 0;
        }
    }

    return -1;
}

float learning_get_skill_proficiency(LearningState* l, const char* name) {
    if (!l || !name) return 0.0f;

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