#include "learning.h"

#include <assert.h>
#include <math.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

void module_create(Module* m, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)m; (void)name; (void)state; (void)init; (void)run; (void)cleanup;
}

int main(void) {
    LearningState state;
    memset(&state, 0, sizeof(state));
    learning_init(&state);

    float weights[8] = {0};
    assert(learning_add_pattern(&state, weights, 0.0f) == 0);
    LearningCheckpoint checkpoint;
    assert(learning_checkpoint_pattern(&state, 0, &checkpoint) == 0);

    const float positive[8] = {1, 0, 0, 0, 0, 0, 0, 0};
    float probability = 0.0f;
    assert(learning_pattern_predict(&state, 0, positive, &probability) == 0);
    assert(probability == 0.5f);
    assert(learning_train_pattern(&state, 0, positive, 1.0f, 0.1f) == 0);
    assert(learning_pattern_predict(&state, 0, positive, &probability) == 0);
    assert(probability > 0.5f);
    assert(state.patterns[0].weights[0] > 0.0f);
    assert(state.patterns[0].sample_count == 1);

    const float before_negative = state.patterns[0].weights[0];
    assert(learning_train_pattern(&state, 0, positive, 0.0f, 0.1f) == 0);
    assert(learning_pattern_predict(&state, 0, positive, &probability) == 0);
    assert(probability < 0.5f);
    assert(state.patterns[0].weights[0] < before_negative);
    assert(state.patterns[0].sample_count == 2);

    const LearningPattern before_invalid = state.patterns[0];
    assert(learning_train_pattern(&state, 0, positive, 2.0f, 0.1f) == -1);
    assert(learning_train_pattern(&state, 0, positive, 1.0f, 0.5f) == -1);
    float invalid[8] = {0};
    invalid[3] = NAN;
    assert(learning_train_pattern(&state, 0, invalid, 1.0f, 0.1f) == -1);
    assert(memcmp(&before_invalid, &state.patterns[0],
                  sizeof(before_invalid)) == 0);

    assert(learning_restore_pattern(&state, &checkpoint) == 0);
    assert(state.patterns[0].bias == checkpoint.bias);
    assert(state.patterns[0].accuracy == checkpoint.accuracy);
    assert(state.patterns[0].sample_count == checkpoint.sample_count);
    assert(memcmp(state.patterns[0].weights, checkpoint.weights,
                  sizeof(checkpoint.weights)) == 0);
    assert(learning_pattern_predict(&state, 0, positive, &probability) == 0);
    assert(probability == 0.5f);
    LearningCheckpoint forged = checkpoint;
    forged.weights[0] = INFINITY;
    assert(learning_restore_pattern(&state, &forged) == -1);
    forged = checkpoint;
    forged.weights[0] = 2.0f;
    assert(learning_restore_pattern(&state, &forged) == -1);
    forged = checkpoint;
    forged.bias = -2.0f;
    assert(learning_restore_pattern(&state, &forged) == -1);

    float output[4] = {0};
    assert(learning_add_experience(&state, (float*)positive, output, 0.8f) == 0);
    assert(state.overall_accuracy == 1.0f);
    assert(learning_add_experience(&state, (float*)positive, output, -0.8f) == 0);
    assert(state.overall_accuracy == 0.5f);
    assert(learning_add_experience(&state, (float*)positive, output, NAN) == -1);
    assert(learning_add_experience(&state, (float*)positive, output, 1.1f) == -1);
    assert(learning_add_experience(&state, (float*)positive, output, -1.1f) == -1);
    float stored_reward = state.experiences[0].reward;
    learning_run(&state);
    assert(state.experiences[0].reward == stored_reward);

    LearningState ring;
    memset(&ring, 0, sizeof(ring));
    float sample[8] = {0};
    for (int i = 0; i < MAX_EXPERIENCES; i++) {
        sample[0] = (float)i;
        assert(learning_add_experience(&ring, sample, output, 0.5f) == 0);
    }
    sample[0] = 1000.0f;
    assert(learning_add_experience(&ring, sample, output, 0.5f) == 0);
    assert(ring.exp_count == MAX_EXPERIENCES);
    assert(ring.experiences[0].input[0] == 1000.0f);
    sample[0] = 1001.0f;
    assert(learning_add_experience(&ring, sample, output, 0.5f) == 0);
    assert(ring.experiences[1].input[0] == 1001.0f);

    LearningState negative;
    memset(&negative, 0, sizeof(negative));
    float negative_output[4] = {42.0f, 0, 0, 0};
    assert(learning_add_experience(&negative, sample, negative_output, -1.0f) == 0);
    float recalled[4] = {0};
    assert(learning_recall_best(&negative, sample, recalled) == 0);
    assert(recalled[0] == 42.0f);

    /* Corrupt records loaded from storage are ignored rather than
     * winning recall through NaN comparison behavior or poisoning output. */
    LearningState damaged;
    memset(&damaged, 0, sizeof(damaged));
    assert(learning_add_experience(&damaged, (float*)positive, output, 0.2f) == 0);
    float preferred_output[4] = {7.0f, 0, 0, 0};
    assert(learning_add_experience(&damaged, (float*)positive, preferred_output, 0.9f) == 0);
    damaged.experiences[1].reward = NAN;
    float best_input[8] = {0}, best_output[4] = {0};
    assert(learning_recall_best(&damaged, best_input, best_output) == 0);
    assert(best_output[0] == output[0]);
    damaged.experiences[0].output[0] = INFINITY;
    assert(learning_recall_best(&damaged, best_input, best_output) == -1);
    assert(learning_recall(&damaged, (float*)positive, best_output) == -1);

    assert(learning_acquire_skill(&state, "testing") == 0);
    assert(learning_acquire_skill(&state, "testing") == -1);
    float proficiency = learning_get_skill_proficiency(&state, "testing");
    assert(learning_practice_skill(&state, "testing") == 0);
    assert(learning_get_skill_proficiency(&state, "testing") == proficiency);
    assert(state.skills[0].usage_count == 1 && !state.skills[0].learned);

    /* A tiny held-out interpolation check for the bounded linear
     * classifier. Train only on x[0] endpoints; score unseen interior
     * values and vary an irrelevant feature. This is a smoke test, not
     * evidence of broad or cross-domain generalization. */
    LearningState heldout;
    memset(&heldout, 0, sizeof(heldout));
    learning_init(&heldout);
    float zero_weights[8] = {0};
    assert(learning_add_pattern(&heldout, zero_weights, 0.0f) == 0);
    int baseline_correct = 0;
    for (int i = 0; i < 20; i++) {
        float input[8] = {0};
        input[0] = (i % 2) ? 0.75f : 0.25f;
        input[1] = (float)(i % 4) / 3.0f;
        float heldout_probability = 0.0f;
        assert(learning_pattern_predict(&heldout, 0, input, &heldout_probability) == 0);
        int target = input[0] >= 0.5f;
        if ((heldout_probability >= 0.5f) == target) baseline_correct++;
    }
    assert(baseline_correct == 10);

    const float train_negative[8] = {0};
    const float train_positive[8] = {1, 0, 0, 0, 0, 0, 0, 0};
    for (int epoch = 0; epoch < 100; epoch++) {
        assert(learning_train_pattern(&heldout, 0, train_negative,
                                      0.0f, 0.1f) == 0);
        assert(learning_train_pattern(&heldout, 0, train_positive,
                                      1.0f, 0.1f) == 0);
    }
    int heldout_correct = 0;
    for (int i = 0; i < 20; i++) {
        float input[8] = {0};
        input[0] = (i % 2) ? 0.75f : 0.25f;
        input[1] = (float)(i % 4) / 3.0f;
        float heldout_probability = 0.0f;
        assert(learning_pattern_predict(&heldout, 0, input, &heldout_probability) == 0);
        int target = input[0] >= 0.5f;
        if ((heldout_probability >= 0.5f) == target) heldout_correct++;
    }
    assert(heldout_correct == 20);
    printf("linear classifier smoke evaluation: baseline %d/20, held-out %d/20\n",
           baseline_correct, heldout_correct);

    /* Feature encoding must not overflow signed counters before casting. */
    Cognition cognition;
    memset(&cognition, 0, sizeof(cognition));
    cognition.predictions_scored = INT_MAX;
    cognition.cycles = INT_MAX;
    cognition.prediction_accuracy = 0.75f;
    cognition.appreciation = 0.5f;
    float encoded_input[8] = {0}, encoded_output[4] = {0};
    assert(learning_encode_scored_outcome(&cognition, "missing-a",
                                          "missing-b", 0.4f, 0.6f, true,
                                          encoded_input, encoded_output) == 0);
    assert(isfinite(encoded_input[3]) && encoded_input[3] > 0.999f);
    assert(isfinite(encoded_input[6]) && encoded_input[6] > 0.999f);
    assert(encoded_input[4] == 0.75f);
    cognition.prediction_accuracy = NAN;
    assert(learning_encode_scored_outcome(&cognition, "missing-a",
                                          "missing-b", 0.4f, 0.6f, true,
                                          encoded_input, encoded_output) == -1);
    cognition.prediction_accuracy = 1.1f;
    assert(learning_encode_scored_outcome(&cognition, "missing-a",
                                          "missing-b", 0.4f, 0.6f, true,
                                          encoded_input, encoded_output) == -1);

    puts("controlled learning tests passed");
    return 0;
}
