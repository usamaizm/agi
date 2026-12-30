#ifndef ATTENTION_H
#define ATTENTION_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_ATTENTION_ITEMS 16
#define MAX_FOCUS_LEVELS 4

typedef enum {
    ATTN_BOTTOM_UP,
    ATTN_TOP_DOWN,
    ATTN_HABITUAL
} AttentionMode;

typedef struct {
    char target[48];
    float priority;
    float salience;
    float novelty;
    float relevance;
    float urgency;
    time_t last_focused;
    int focus_count;
    AttentionMode mode;
} AttentionItem;

typedef struct {
    AttentionItem items[MAX_ATTENTION_ITEMS];
    int item_count;
    int current_focus;
    float focus_levels[MAX_FOCUS_LEVELS];
    float current_attention_span;
    float attention_decay;
    float inhibition_factor;
    time_t last_shift;
    int total_shifts;
} AttentionState;

void attention_init(void* state);
void attention_run(void* state);
void attention_cleanup(void* state);

int attention_focus(AttentionState* a, const char* target, float priority);
int attention_shift(AttentionState* a, const char* new_target);
void attention_degrade(AttentionState* a, float amount);
float attention_get_current(AttentionState* a);

void attention_compute_salience(AttentionState* a, int index);
int attention_get_spotlight(AttentionState* a, const char** out_targets, int max_targets);
void attention_top_down(AttentionState* a, const char* goal, float strength);
void attention_bottom_up(AttentionState* a, const char* stimulus, float novelty, float urgency);
int attention_select_next(AttentionState* a);

/* Binary MSG_NOTIFY payload for attention_handle_message. Text
 * field is NUL-terminated and zero-padded. */
typedef struct {
    char target[48];
    float priority; /* finite, 0..1 */
} AttentionFocusMsg;

/* Real handler (dummy-handler tranche 5): MSG_NOTIFY with an exact
 * AttentionFocusMsg explicitly focuses a producer-named target at a
 * producer-reported priority (attention_focus). Any other type/size,
 * malformed text field, non-finite/out-of-range priority, or a full
 * item table with a new target is rejected (-1) with state
 * untouched. */
int attention_handle_message(const Message* msg);

/* Handler tranche 8: typed MSG_REQUEST commands invoking the real
 * attention APIs. Remote-origin, bad magic/op, malformed text, and
 * non-finite/out-of-range values reject (-1) state untouched.
 * SHIFT requires an already-tracked target (no creation by shift);
 * TOP_DOWN requires a tracked target containing the goal;
 * SELECT_NEXT abstains (-1) when nothing is tracked. */
#define ATTENTION_CMD_MAGIC 0x41545431u /* "ATT1" */
typedef enum {
    ATTENTION_CMD_SHIFT = 1,
    ATTENTION_CMD_TOP_DOWN,
    ATTENTION_CMD_BOTTOM_UP,
    ATTENTION_CMD_DEGRADE,
    ATTENTION_CMD_SELECT_NEXT
} AttentionCmdOp;
typedef struct {
    uint32_t magic;
    int32_t op;            /* AttentionCmdOp */
    char target[48];       /* zero-padded; empty only for DEGRADE/SELECT_NEXT */
    float value;           /* strength/novelty/amount, finite 0..1 */
    float urgency;         /* BOTTOM_UP only, finite 0..1; else 0 */
} AttentionCmdMsg;

AttentionState* attention_module_state(void);
Module* attention_module(void);

#endif
