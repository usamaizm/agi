#include "context.h"
#include <stdio.h>
#include <string.h>

static SystemContext global_context = {0};
static int context_initialized = 0;

void context_init(void) {
    if (context_initialized) return;
    global_context.tick = 0;
    global_context.score = 0.0f;
    global_context.action_count = 0;
    context_initialized = 1;
}

SystemContext* context_get(void) {
    if (!context_initialized) {
        context_init();
    }
    return &global_context;
}

void context_reset(void) {
    global_context.tick = 0;
    global_context.score = 0.0f;
    global_context.action_count = 0;
}

void context_increment_tick(void) {
    global_context.tick++;
}

void context_add_reward(float value, int module_id) {
    if (!context_initialized) context_init();
    emit_action(&global_context, ACTION_REWARD, value, module_id);
}

void context_add_penalty(float value, int module_id) {
    if (!context_initialized) context_init();
    emit_action(&global_context, ACTION_PENALTY, value, module_id);
}

float context_get_score(void) {
    if (!context_initialized) context_init();
    return evaluate_actions(&global_context);
}

int context_get_tick(void) {
    if (!context_initialized) context_init();
    return global_context.tick;
}

SystemContext* agi_context(void) {
    return context_get();
}
