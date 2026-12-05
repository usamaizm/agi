#include "adapt.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static AdaptState adapt_state = {0};

void adapt_init(void* state) {
    AdaptState* a = (AdaptState*)state;
    a->adaptation_count = 0;
    a->learning_rate = 0.1f;
    a->adaptation_rate = 0.05f;
    a->success_rate = 0.5f;
    a->failed_attempts = 0;
    a->last_adaptation = time(NULL);
    a->convergence_threshold = 0.01f;
    printf("[Adapt] Module initialized, learning rate: %.3f\n", a->learning_rate);
}

void adapt_record(AdaptState* a, const char* parameter, float old_val, float new_val, float improvement) {
    if (!a || !parameter) return;
    if (a->adaptation_count >= MAX_ADAPTATIONS) {
        for (int i = 0; i < MAX_ADAPTATIONS - 1; i++) {
            a->adaptations[i] = a->adaptations[i + 1];
        }
        a->adaptation_count = MAX_ADAPTATIONS - 1;
    }

    Adaptation* ad = &a->adaptations[a->adaptation_count++];
    strncpy(ad->parameter, parameter, 31);
    ad->parameter[31] = '\0';
    ad->old_value = old_val;
    ad->new_value = new_val;
    ad->improvement = improvement;
    ad->timestamp = time(NULL);

    if (improvement > 0) {
        a->success_rate = a->success_rate * 0.9f + 0.1f;
    } else {
        a->failed_attempts++;
        a->success_rate = a->success_rate * 0.9f;
    }
}

int adapt_auto_tune(AdaptState* a, const char* parameter, float current, float target) {
    if (!a || !parameter) return 0;

    float diff = target - current;
    float adjustment = diff * a->learning_rate;

    if (adjustment > a->convergence_threshold) {
        float old_val = current;
        float new_val = current + adjustment;
        float improvement = (target - new_val < target - current) ? 1.0f : -1.0f;
        adapt_record(a, parameter, old_val, new_val, improvement);
        a->last_adaptation = time(NULL);
        return 1;
    }
    return 0;
}

float adapt_get_learning_rate(AdaptState* a) {
    return a ? a->learning_rate : MIN_LEARNING_RATE;
}

void adapt_adjust_learning_rate(AdaptState* a, float success) {
    if (!a) return;

    if (success > 0.5f) {
        a->learning_rate *= 1.1f;
    } else if (success < 0.3f) {
        a->learning_rate *= 0.9f;
    }

    if (a->learning_rate > MAX_LEARNING_RATE) {
        a->learning_rate = MAX_LEARNING_RATE;
    }
    if (a->learning_rate < MIN_LEARNING_RATE) {
        a->learning_rate = MIN_LEARNING_RATE;
    }
}

void adapt_run(void* state) {
    AdaptState* a = (AdaptState*)state;
    SystemContext* ctx = agi_context();
    if (!a || !ctx) return;

    if (a->adaptation_count > 0 && a->success_rate > 0.4f) {
        emit_action(ctx, 1, a->success_rate * 0.05f, 106);
    }

    if (a->failed_attempts > 10) {
        adapt_adjust_learning_rate(a, a->success_rate);
        a->failed_attempts = 0;
    }

    a->adaptation_rate = a->learning_rate * 0.5f;
}

void adapt_cleanup(void* state) {
    AdaptState* a = (AdaptState*)state;
    if (a) {
        printf("[Adapt] Total adaptations: %d\n", a->adaptation_count);
        printf("[Adapt] Success rate: %.2f%%\n", a->success_rate * 100.0f);
        printf("[Adapt] Final learning rate: %.4f\n", a->learning_rate);
    }
}

AdaptState* adapt_module_state(void) {
    return &adapt_state;
}

Module* adapt_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "adapt", &adapt_state, adapt_init, adapt_run, adapt_cleanup);
    }
    return &m;
}
