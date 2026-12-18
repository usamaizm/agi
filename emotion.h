#ifndef EMOTION_H
#define EMOTION_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define EMOTION_CURIOSITY 0
#define EMOTION_REWARD 1
#define EMOTION_ATTENTION 2
#define EMOTION_STRESS 3
#define EMOTION_PLEASURE 4

typedef struct {
    float dimensions[5]; 
    float homeostasis_target[5];
    float drive[5];
    time_t last_update;
} EmotionState;

void emotion_init(void* state);
void emotion_run(void* state);
void emotion_cleanup(void* state);

/* Binary MSG_NOTIFY payload for emotion_handle_message. */
typedef struct {
    int32_t dimension; /* EMOTION_CURIOSITY/ATTENTION/STRESS only */
    float value;       /* finite, 0..1 */
} EmotionObserveMsg;

/* Real handler (dummy-handler tranche 3): MSG_NOTIFY with an exact
 * EmotionObserveMsg records a producer-reported observation of the
 * curiosity, attention, or stress dimension. Reward and pleasure
 * are rejected: they remain neutral until explicit task outcomes
 * exist (fabricated-reward removal), so no message can synthesize
 * them. Any other type/size, unknown or reward/pleasure dimension,
 * or non-finite/out-of-range value is rejected (-1) with state
 * untouched. */
int emotion_handle_message(const Message* msg);

EmotionState* emotion_module_state(void);
Module* emotion_module(void);

#endif