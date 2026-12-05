#ifndef CONTEXT_H
#define CONTEXT_H

#include "module.h"

void context_init(void);
SystemContext* context_get(void);
void context_reset(void);
void context_increment_tick(void);
void context_add_reward(float value, int module_id);
void context_add_penalty(float value, int module_id);
float context_get_score(void);
int context_get_tick(void);

#endif
