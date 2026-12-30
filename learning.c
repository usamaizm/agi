#include "learning.h"
#include "protocols.h"
#include "module.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <time.h>
#include <math.h>

static LearningState learning_state = {0};

/* Persisted/caller-owned experience records are not trusted merely
 * because they occupy a live slot. Recall must never let NaN rewards
 * or non-finite vectors silently influence selection or predictions. */
static int learning_experience_valid(const Experience* e) {
    if (!e || !isfinite(e->reward) || e->reward < -1.0f ||
        e->reward > 1.0f || e->usage_count < 0) return 0;
    for (int i = 0; i < 8; ++i)
        if (!isfinite(e->input[i])) return 0;
    for (int i = 0; i < 4; ++i)
        if (!isfinite(e->output[i])) return 0;
    return 1;
}

void learning_init(void* state) {
    LearningState* l = (LearningState*)state;
    if (!l) return;
    memset(l, 0, sizeof(*l));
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
    /* Milestone D (D2): the tick counter skill decay is keyed to. */
    l->run_ticks = 0;

    l->skills[l->skill_count].name[0] = '\0';
    printf("[Learning] Module initialized\n");
}

void learning_run(void* state) {
    /*
     * Learning is intentionally event-driven and explicit. A periodic module
     * tick must not reinterpret stored rewards as commands or silently alter
     * model state; callers use the validated learning APIs below.
     *
     * Milestone D (D2) carves out exactly one deliberate tick mutation:
     * skill forgetting (DQ4). A skill not practiced since the last tick
     * decays 0.01 per tick, floored at the 0.1 acquire floor, and stops
     * counting as learned below 0.8; a practice between runs protects
     * the skill from the next run's decay (one grace tick). Everything
     * else the no-op protected stays protected: a tick never touches
     * experiences or rewards (the merged test pins experience rewards
     * unchanged across a tick), never emits an action, and never
     * touches patterns or counters.
     */
    LearningState* l = (LearningState*)state;
    if (!l || l->skill_count < 0 || l->skill_count > MAX_SKILLS ||
        l->run_ticks < 0) return;
    for (int i = 0; i < l->skill_count; i++) {
        if (l->skills[i].last_practice_tick < l->run_ticks) {
            l->skills[i].proficiency = fmaxf(0.1f, l->skills[i].proficiency - 0.01f);
            if (l->skills[i].proficiency < 0.8f) l->skills[i].learned = false;
        }
    }
    if (l->run_ticks < INT_MAX) l->run_ticks++;
}

void learning_cleanup(void* state) {
    LearningState* l = (LearningState*)state;
    if (l) {
        printf("[Learning] Experiences: %d, LearningPatterns: %d, Skills: %d\n",
               l->exp_count, l->pattern_count, l->skill_count);
        printf("[Learning] Total learnings: %d, Success rate: %.2f%%\n",
               l->total_learnings,
               l->total_learnings > 0 ? ((float)l->successful_learnings * 100.0f / (float)l->total_learnings) : 0);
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
    /* Milestone D (D2): when the buffer is full, evict the
     * lowest-reward experience; a successful experience (reward >
     * 0.5) is never evicted while an unsuccessful one exists. Ties
     * resolve to the ring position -- the slot the plain ring would
     * overwrite next -- so a store whose rewards all tie keeps the
     * ring order the merged test pins (test_learning_control's ring
     * case fills every slot at reward 0.5). */
    int slot;
    if (l->exp_count < MAX_EXPERIENCES) {
        slot = l->exp_count;
    } else {
        int victim = l->exp_index;
        float victim_reward = l->experiences[victim].reward;
        for (int k = 1; k < MAX_EXPERIENCES; k++) {
            int i = (l->exp_index + k) % MAX_EXPERIENCES;
            if (l->experiences[i].reward < victim_reward) {
                victim_reward = l->experiences[i].reward;
                victim = i;
            }
        }
        slot = victim;
    }
    Experience* e = &l->experiences[slot];
    for (int i = 0; i < 8; i++) e->input[i] = input[i];
    for (int i = 0; i < 4; i++) e->output[i] = output[i];
    e->reward = reward;
    e->timestamp = time(NULL);
    e->usage_count = 0;

    if (l->exp_count < MAX_EXPERIENCES) l->exp_count++;
    l->exp_index = (slot + 1) % MAX_EXPERIENCES;

    l->total_learnings++;
    if (reward > 0.5f) l->successful_learnings++;

    l->overall_accuracy = (float)l->successful_learnings / (float)l->total_learnings;

    return 0;
}

int learning_recall(LearningState* l, float* input, float* output) {
    if (!l || !input || !output || l->exp_count < 0 ||
        l->exp_count > MAX_EXPERIENCES) return -1;
    for (int j = 0; j < 8; j++) if (!isfinite(input[j])) return -1;
    if (l->exp_count == 0) return -1;

    int best_idx = -1;
    float best_similarity = -1.0f;

    for (int i = 0; i < l->exp_count; i++) {
        if (!learning_experience_valid(&l->experiences[i])) continue;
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
        if (l->experiences[best_idx].usage_count < INT_MAX)
            l->experiences[best_idx].usage_count++;
        return 0;
    }

    return -1;
}

int learning_recall_best(LearningState* l, float* input, float* output) {
    if (!l || !input || !output || l->exp_count < 0 ||
        l->exp_count > MAX_EXPERIENCES) return -1;
    if (l->exp_count == 0) return -1;

    int best_idx = -1;
    float best_reward = -INFINITY;

    for (int i = 0; i < l->exp_count; i++) {
        if (!learning_experience_valid(&l->experiences[i])) continue;
        if (l->experiences[i].reward > best_reward) {
            best_reward = l->experiences[i].reward;
            best_idx = i;
        }
    }

    if (best_idx >= 0) {
        /* Milestone D (D2): the recalled experience is returned
         * whole (input and output); the D store test pins the input
         * copy. Recalling is also a use, so usage_count grows. */
        for (int i = 0; i < 8; i++) {
            input[i] = l->experiences[best_idx].input[i];
        }
        for (int i = 0; i < 4; i++) {
            output[i] = l->experiences[best_idx].output[i];
        }
        if (l->experiences[best_idx].usage_count < INT_MAX)
            l->experiences[best_idx].usage_count++;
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
    if (!l || !input || l->pattern_count <= 0 ||
        l->pattern_count > MAX_PATTERNS) return -1;
    for (int j = 0; j < 8; j++) if (!isfinite(input[j])) return -1;

    int best_pattern = -1;
    /* Milestone D (D2, Deviation 30): a pattern is recognized only
     * when its activation is positive. Main's -1.0f start reported
     * the least-negative pattern as recognized even when no pattern
     * fired; the D store test pins that a negative input matches no
     * pattern (-1). No production caller exists; the only caller is
     * the D store test. */
    float best_activation = 0.0f;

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
        /* Milestone D (D2, Deviation 31): inputs must be in [0,1],
         * the encoder's range; main rejected only non-finite inputs.
         * The D store test pins that a 1.5f input is rejected.
         * test_learning_control's trainer inputs are all in [0,1]
         * (or NaN, already rejected), so the merged test is
         * unaffected. */
        if (!isfinite(input[i]) || input[i] < 0.0f || input[i] > 1.0f ||
            !isfinite(p->weights[i]) ||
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

/* Milestone D (D2): encode a scored prediction outcome. input[0]
 * is the strength BEFORE the update (the strength that produced the
 * prediction); output[1] is the strength AFTER it. */
int learning_encode_scored_outcome(const Cognition* c, const char* from, const char* to,
                                   float strength_before, float strength_after,
                                   bool occurred, float* input, float* output)
{
    if (!c || !from || !to || !input || !output) return -1;
    if (!isfinite(strength_before) || !isfinite(strength_after) ||
        strength_before < 0.0f || strength_before > 1.0f ||
        strength_after < 0.0f || strength_after > 1.0f) {
        return -1;
    }
    if (c->concept_count < 0 || c->concept_count > MAX_CONCEPTS ||
        c->predictions_scored < 0 || c->cycles < 0 ||
        !isfinite(c->appreciation) ||
        !isfinite(c->prediction_accuracy) ||
        (c->prediction_accuracy != -1.0f &&
         (c->prediction_accuracy < 0.0f ||
          c->prediction_accuracy > 1.0f))) return -1;
    float act_from = 0.0f, act_to = 0.0f;
    for (int i = 0; i < c->concept_count; i++) {
        if (strcmp(c->concepts[i].name, from) == 0) act_from = c->concepts[i].activation;
        if (strcmp(c->concepts[i].name, to) == 0) act_to = c->concepts[i].activation;
    }
    if (!isfinite(act_from) || !isfinite(act_to)) return -1;
    int scored = c->predictions_scored;
    /* Promote before addition: the counters are signed ints and may be
     * INT_MAX, so adding before conversion would invoke signed overflow. */
    float scored_fraction = scored > 0
        ? (float)scored / ((float)scored + 10.0f) : 0.0f;
    float accuracy = c->prediction_accuracy >= 0.0f
        ? c->prediction_accuracy : 0.5f;
    input[0] = strength_before;
    input[1] = act_from;
    input[2] = act_to;
    input[3] = scored_fraction;
    input[4] = accuracy;
    input[5] = c->appreciation;
    input[6] = (float)c->cycles / ((float)c->cycles + 1000.0f);
    input[7] = 0.0f;
    output[0] = occurred ? 1.0f : 0.0f;
    output[1] = strength_after;
    output[2] = 0.0f;
    output[3] = 0.0f;
    return 0;
}

/* Milestone D (D2): adapt the learning rate from a scored-outcome
 * utility ratio. This is the counter_factual rule, relocated:
 * learning_rate += utility_ratio * 0.02, clamped to [0.01, 0.5]. */
int learning_adapt_rate(LearningState* l, float utility_ratio)
{
    if (!l) return -1;
    if (!isfinite(utility_ratio) || utility_ratio < 0.0f || utility_ratio > 1.0f) return -1;
    l->learning_rate = fminf(0.5f, fmaxf(0.01f, l->learning_rate + utility_ratio * 0.02f));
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
    /* Milestone D (D2): the tick at which the skill was acquired. */
    s->last_practice_tick = l->run_ticks;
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
            /* Milestone D (D2): a practice between runs protects the
             * skill from the next run's decay (one grace tick). */
            l->skills[i].last_practice_tick = l->run_ticks;
            return 0;
        }
    }

    return -1;
}

/* Milestone D (D2): record a practice backed by a scored successful
 * outcome -- the separately validated feedback that
 * learning_practice_skill's contract refers to. Proficiency grows
 * learning_rate * (1 - proficiency) per scored success and the skill
 * counts as learned above 0.8. Bare practice records only and never
 * grows proficiency (merged #125 rule, pinned by
 * test_learning_control). */
int learning_record_scored_practice(LearningState* l, const char* name) {
    if (!l || !name || !name[0] || l->skill_count < 0 ||
        l->skill_count > MAX_SKILLS) return -1;

    for (int i = 0; i < l->skill_count; i++) {
        if (strcmp(l->skills[i].name, name) == 0) {
            if (l->skills[i].usage_count == INT_MAX ||
                !isfinite(l->skills[i].proficiency) ||
                l->skills[i].proficiency < 0.0f ||
                l->skills[i].proficiency > 1.0f ||
                !isfinite(l->learning_rate) ||
                l->learning_rate < 0.0f || l->learning_rate > 1.0f)
                return -1;
            l->skills[i].proficiency += l->learning_rate * (1.0f - l->skills[i].proficiency);
            l->skills[i].usage_count++;
            l->skills[i].last_practiced = time(NULL);
            l->skills[i].last_practice_tick = l->run_ticks;
            if (l->skills[i].proficiency > 0.8f) l->skills[i].learned = true;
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

/* Milestone D (D4): explicit forgetting. See learning.h for the
 * contract, including the protected classes these paths respect. */
int learning_forget_skill(LearningState* l, const char* name) {
    if (!l || !name || !name[0] || l->skill_count < 0 ||
        l->skill_count > MAX_SKILLS) return -1;
    for (int i = 0; i < l->skill_count; i++) {
        if (strcmp(l->skills[i].name, name) == 0) {
            for (int j = i + 1; j < l->skill_count; j++)
                l->skills[j - 1] = l->skills[j];
            l->skill_count--;
            memset(&l->skills[l->skill_count], 0, sizeof(Skill));
            return 0;
        }
    }
    return -1;
}

int learning_forget_pattern(LearningState* l, int pattern_index) {
    if (!l || l->pattern_count < 0 || l->pattern_count > MAX_PATTERNS ||
        pattern_index < 0 || pattern_index >= l->pattern_count) return -1;
    if (!l->patterns[pattern_index].active) return -1;
    l->patterns[pattern_index].active = false;
    return 0;
}


/* Tranche 2 command helpers: padded fixed-size strings must be
 * NUL-terminated with zero padding (goal-handler precedent), and
 * replies ride MSG_RESPONSE echoing the correlation id. */
static int cmd_str_valid(const char* s, size_t cap, int allow_empty) {
    const char* end = (const char*)memchr(s, 0, cap);
    if (!end || (!allow_empty && end == s)) return 0;
    for (const char* p = end + 1; p < s + cap; ++p)
        if (*p != 0) return 0;
    return 1;
}

static void learning_cmd_reply(const Message* msg, const LearningCommandReplyMsg* reply) {
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "learning");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
}

static int learning_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(LearningCommandMsg))
        return -1;
    LearningCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.name, sizeof(cmd.name), 0)) return -1;
    LearningState* l = learning_module_state();
    int rc;
    switch ((LearningCommand)cmd.command) {
        case LEARNING_COMMAND_ACQUIRE_SKILL:
            rc = learning_acquire_skill(l, cmd.name);
            break;
        case LEARNING_COMMAND_PRACTICE_SKILL:
            rc = learning_practice_skill(l, cmd.name);
            break;
        case LEARNING_COMMAND_QUERY_SKILL:
            rc = 0;
            break;
        default:
            return -1;
    }
    LearningCommandReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.command = cmd.command;
    for (int i = 0; i < l->skill_count; i++) {
        if (strcmp(l->skills[i].name, cmd.name) == 0) {
            reply.result = 1;
            reply.value = l->skills[i].usage_count;
            reply.value_f = l->skills[i].proficiency;
            break;
        }
    }
    learning_cmd_reply(msg, &reply);
    if (cmd.command == LEARNING_COMMAND_QUERY_SKILL)
        return reply.result ? 0 : -1;
    return rc;
}

int learning_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return learning_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(LearningReportMsg)) {
        return -1;
    }
    LearningReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    const LearningState* l = learning_module_state();
    if (l->exp_count < 0 || l->exp_count > MAX_EXPERIENCES ||
        l->exp_index < 0 || l->exp_index >= MAX_EXPERIENCES ||
        l->pattern_count < 0 || l->pattern_count > MAX_PATTERNS ||
        l->skill_count < 0 || l->skill_count > MAX_SKILLS ||
        l->total_learnings < 0 || l->successful_learnings < 0 ||
        l->successful_learnings > l->total_learnings ||
        l->run_ticks < 0) {
        return -1;
    }
    int64_t active_patterns = 0, learned_skills = 0;
    for (int i = 0; i < l->pattern_count; i++)
        if (l->patterns[i].active) active_patterns++;
    for (int i = 0; i < l->skill_count; i++)
        if (l->skills[i].learned) learned_skills++;
    if (payload.exp_count != (int64_t)l->exp_count ||
        payload.exp_index != (int64_t)l->exp_index ||
        payload.pattern_count != (int64_t)l->pattern_count ||
        payload.active_pattern_count != active_patterns ||
        payload.skill_count != (int64_t)l->skill_count ||
        payload.learned_skill_count != learned_skills ||
        payload.total_learnings != (int64_t)l->total_learnings ||
        payload.successful_learnings !=
            (int64_t)l->successful_learnings ||
        payload.run_ticks != (int64_t)l->run_ticks ||
        payload.learning_rate != l->learning_rate ||
        payload.decay_rate != l->decay_rate ||
        payload.reinforcement_strength != l->reinforcement_strength ||
        payload.overall_accuracy != l->overall_accuracy) {
        return -1;
    }
    return 0;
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
