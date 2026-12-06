#ifndef CONTEXT_H
#define CONTEXT_H

/*
 * context.h — SystemContext: shared runtime state + reward buffer.
 *
 * The reward buffer currently has emitters but no readers, and
 * many emitters add reward for merely existing — treat reward
 * values as unverified until the reward policy is decided
 * (docs/CONCEPTS.md NS-6). Prefer explicit message passing
 * (docs/PROTOCOLS.md) over new context coupling.
 */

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
