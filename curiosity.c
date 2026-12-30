#include "curiosity.h"
#include "semantic_web.h"
#include "memory_safety.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define UCB_DEFAULT_C 1.414f
#define INFO_GAIN_DECAY 0.95f
#define EXPLORATION_BOOST 0.1f

static curiosity_state state;

void curiosity_init(void* state_ptr) {
    curiosity_state* cs = (curiosity_state*)state_ptr;
    cs->drive_level = 0.5f;
    cs->novelty_seek = 0.7f;
    cs->exploration_bias = 0.3f;
    cs->questions_asked = 0;
    cs->knowledge_gained = 0;
    cs->info_gain_total = 0.0f;
    cs->total_exploration_steps = 0;
    cs->known_count = 0;
    cs->ucb_c_parameter = UCB_DEFAULT_C;
}

void curiosity_run(void* state_ptr) {
    curiosity_state* cs = (curiosity_state*)state_ptr;
    if (!cs) return;
    curiosity_tick();
    /* Milestone D (DQ2): the heuristic reward formerly emitted here
     * (when knowledge gained outpaced questions asked) is removed.
     * A scalar reward that is not a scored outcome is theater; the
     * only reward that reaches the UCB policy now comes from
     * curiosity_record_outcome, called by the outcome router. */
    if (cs->total_exploration_steps > 0 && cs->total_exploration_steps % 5 == 0) {
        cs->ucb_c_parameter = fminf(2.0f, cs->ucb_c_parameter + 0.01f);
    }
}

void curiosity_cleanup(void* state_ptr) {
    (void)state_ptr;
}

curiosity_state* curiosity_get(void) {
    return &state;
}

int curiosity_should_explore(const char* word) {
    if (!word) return 0;
    int idx = semantic_web_find(word);
    if (idx < 0) return 1;

    const web_node* wn = semantic_web_node(idx);
    if (!wn) return 1;

    if (wn->familiarity < state.exploration_bias && state.drive_level > 0.3f) {
        return 1;
    }

    int total_edges = 0;
    int meaningful = 0;
    for (int e = 0; e < wn->edge_count; e++) {
        total_edges++;
        if (wn->edges[e].type != link_related) meaningful++;
    }
    if (total_edges < 2 && state.drive_level > 0.4f) return 1;
    if (meaningful == 0 && total_edges > 0 && state.drive_level > 0.5f) return 1;

    return 0;
}

void curiosity_ask_about(const char* word, char* output, int output_size) {
    if (!word || !output) return;
    int idx = semantic_web_find(word);

    if (idx >= 0) {
        const web_node* wn = semantic_web_node(idx);
        if (wn && wn->definition[0]) {
            int t = rand() % 4;
            const char* known_templates[] = {
                "I know %s as %s. What else?",
                "I learned %s means %s. Tell me more.",
                "%s: %s. Expand my understanding.",
                "I understand %s as %s. Continue."
            };
            safe_snprintf(output, (size_t)output_size,
                          known_templates[t], wn->word, wn->definition);
            state.questions_asked++;
            return;
        }
    }

    const char* templates[] = {
        "What is %s?",
        "Tell me about %s.",
        "I want to understand %s.",
        "What does %s mean?",
        "Explain %s to me.",
        "Teach me about %s."
    };
    int t = rand() % 6;
    safe_snprintf(output, (size_t)output_size, templates[t], word);
    state.questions_asked++;
}

void curiosity_learned(const char* word) {
    if (!word) return;
    state.knowledge_gained++;
    state.drive_level = fminf(1.0f, state.drive_level + 0.03f);
    if (state.knowledge_gained > state.questions_asked * 2) {
        state.exploration_bias = fminf(1.0f, state.exploration_bias + 0.02f);
    }
    /* Milestone D (DQ2): the constant 0.5 reward formerly banked
     * here is removed. Learning a word is not a scored outcome, so
     * it must not invent UCB reward. Rewards arrive only through
     * curiosity_record_outcome. */
    state.info_gain_total += 0.1f;
}

int curiosity_record_outcome(const char* word, float reward) {
    if (!word || word[0] == '\0' || !isfinite(reward) || reward < 0.0f || reward > 1.0f) return -1;
    curiosity_update_reward(&state, word, reward);
    return 0;
}

void curiosity_tick(void) {
    if (state.questions_asked > state.knowledge_gained + 5) {
        state.drive_level = fmaxf(0.1f, state.drive_level - 0.05f);
    }
    if (state.questions_asked == 0 && state.knowledge_gained > 0) {
        state.drive_level = fminf(1.0f, state.drive_level + 0.02f);
    }
    state.novelty_seek = 0.5f + (state.drive_level - 0.5f) * 0.5f;
    state.info_gain_total *= INFO_GAIN_DECAY;
}

float curiosity_ucb_value(curiosity_state* cs, int index) {
    if (!cs || index < 0 || index >= cs->known_count) return 0.0f;
    CuriosityOption* opt = &cs->known[index];
    if (opt->times_selected == 0) return 1.0e10f;
    float exploitation = opt->times_selected > 0 ? opt->total_reward / (float)opt->times_selected : 0;
    float exploration = cs->ucb_c_parameter * sqrtf(logf((float)cs->total_exploration_steps + 1) / (float)opt->times_selected);
    return exploitation + exploration;
}

int curiosity_select_ucb(curiosity_state* cs) {
    if (!cs || cs->known_count == 0) return -1;
    int best = 0;
    float best_val = -1.0f;
    for (int i = 0; i < cs->known_count; i++) {
        cs->known[i].ucb_value = curiosity_ucb_value(cs, i);
        if (cs->known[i].ucb_value > best_val) {
            best_val = cs->known[i].ucb_value;
            best = i;
        }
    }
    cs->known[best].times_selected++;
    cs->total_exploration_steps++;
    return best;
}

void curiosity_register_option(curiosity_state* cs, const char* word) {
    if (!cs || !word || cs->known_count >= CURIOSITY_KNOWN_MAX) return;
    for (int i = 0; i < cs->known_count; i++) {
        if (strcmp(cs->known[i].word, word) == 0) return;
    }
    CuriosityOption* opt = &cs->known[cs->known_count++];
    safe_strcpy(opt->word, word, CURIOSITY_WORD_MAX);
    opt->times_selected = 0;
    opt->total_reward = 0.0f;
    opt->ucb_value = 0.0f;
}

void curiosity_update_reward(curiosity_state* cs, const char* word, float reward) {
    if (!cs || !word) return;
    for (int i = 0; i < cs->known_count; i++) {
        if (strcmp(cs->known[i].word, word) == 0) {
            cs->known[i].total_reward += reward;
            return;
        }
    }
    curiosity_register_option(cs, word);
    for (int i = 0; i < cs->known_count; i++) {
        if (strcmp(cs->known[i].word, word) == 0) {
            cs->known[i].total_reward += reward;
            return;
        }
    }
}

float curiosity_compute_info_gain(curiosity_state* cs, const char* new_info) {
    if (!cs || !new_info) return 0.0f;
    int idx = semantic_web_find(new_info);
    if (idx >= 0) {
        const web_node* wn = semantic_web_node(idx);
        if (wn) {
            float familiarity = wn->familiarity;
            float gain = 1.0f - familiarity;
            gain *= cs->drive_level;
            return fmaxf(0.0f, gain);
        }
    }
    return 0.8f * cs->drive_level;
}
