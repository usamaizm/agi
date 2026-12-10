#ifndef CURIOSITY_H
#define CURIOSITY_H

#include <stdbool.h>
#include "module.h"

#define CURIOSITY_KNOWN_MAX 64
#define CURIOSITY_WORD_MAX 32

typedef struct {
    char word[CURIOSITY_WORD_MAX];
    int times_selected;
    float total_reward;
    float ucb_value;
} CuriosityOption;

typedef struct {
    float drive_level;
    float novelty_seek;
    float exploration_bias;
    int questions_asked;
    int knowledge_gained;
    float info_gain_total;
    int total_exploration_steps;

    CuriosityOption known[CURIOSITY_KNOWN_MAX];
    int known_count;
    float ucb_c_parameter;
    long last_updated;
} curiosity_state;

void curiosity_init(void* state);
void curiosity_run(void* state);
void curiosity_cleanup(void* state);

curiosity_state* curiosity_get(void);
int curiosity_should_explore(const char* word);
void curiosity_ask_about(const char* word, char* output, int output_size);
void curiosity_learned(const char* word);
void curiosity_tick(void);

/* Milestone D (DQ2): record a scored outcome as a UCB reward for
 * the option named by the prediction's consequent. A correct
 * outcome banks 1.0, an incorrect outcome banks 0.0 (the absence
 * of reward is the signal, not a penalty). This is the ONLY path
 * by which a scalar reward reaches the UCB policy: the constant
 * reward formerly banked by curiosity_learned was removed, and no
 * other caller may invent one. Returns 0 on success, -1 on bad
 * arguments. */
int curiosity_record_outcome(const char* word, float reward);

float curiosity_ucb_value(curiosity_state* cs, int index);
int curiosity_select_ucb(curiosity_state* cs);
void curiosity_register_option(curiosity_state* cs, const char* word);
void curiosity_update_reward(curiosity_state* cs, const char* word, float reward);
float curiosity_compute_info_gain(curiosity_state* cs, const char* new_info);

#endif
