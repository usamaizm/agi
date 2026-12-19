#ifndef SELF_H
#define SELF_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_SELF_BELIEFS 24
#define MAX_SELF_NARRATIVE 8
#define MAX_SELF_BELIEF_LEN 64
#define MAX_NARRATIVE_LEN 128

typedef struct {
    char belief[MAX_SELF_BELIEF_LEN];
    float confidence;
    time_t formed;
    int times_reinforced;
} SelfBelief;

typedef struct {
    char narrative[MAX_NARRATIVE_LEN];
    time_t timestamp;
    float impact;
} SelfNarrative;

typedef struct {
    SelfBelief beliefs[MAX_SELF_BELIEFS];
    int belief_count;
    SelfNarrative narratives[MAX_SELF_NARRATIVE];
    int narrative_count;
    char self_name[32];
    float self_esteem;        /* -1 = unreported */
    float identity_coherence; /* -1 = unreported */
    time_t last_reflection;
} SelfState;

void self_init(void* state);
void self_run(void* state);
void self_cleanup(void* state);

/* Appends exactly; a belief that does not fit whole, a
 * duplicate, or a confidence outside finite 0..1 rejects
 * instead of truncating or averaging into the recorded
 * belief. */
int self_add_belief(SelfState* s, const char* belief, float confidence);
/* Appends exactly; a narrative that does not fit whole
 * or an impact outside finite -1..1 rejects, and
 * self-esteem is left exactly as reported. */
int self_add_narrative(SelfState* s, const char* narrative, float impact);
/* Records a name that fits whole exactly (empty clears);
 * a name that would truncate leaves the recorded name
 * untouched. */
void self_set_name(SelfState* s, const char* name);
const char* self_get_name(SelfState* s);
/* Recorded coherence exactly; -1 on NULL or unreported. */
float self_get_coherence(SelfState* s);

/* Binary MSG_NOTIFY payload: one producer-reported belief
 * appended exactly, with name/esteem/coherence/reflection
 * totals recorded exactly; nothing is believed, narrated,
 * or reflected on by message and narratives are untouched.
 * An empty belief reports the totals only, with a zero
 * belief descriptor. confidence is finite 0..1, formed
 * >= 0 (0 = unreported), times_reinforced >= 1 for a
 * reported belief (0 in the zero descriptor),
 * esteem/coherence -1 (unreported) or finite 0..1,
 * last_reflection >= 0. */
typedef struct {
    char belief[MAX_SELF_BELIEF_LEN]; /* zero-padded */
    float confidence;                 /* finite 0..1 */
    int64_t formed;                   /* >= 0 */
    int32_t times_reinforced;         /* >= 1, 0 if empty */
    char self_name[32];               /* zero-padded */
    float self_esteem;                /* -1 or finite 0..1 */
    float identity_coherence;         /* -1 or finite 0..1 */
    int64_t last_reflection;          /* >= 0 */
} SelfReportMsg;

/* Real handler (dummy-handler tranche 37): MSG_NOTIFY
 * SelfReportMsg appends the producer-reported belief
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int self_handle_message(const Message* msg);

SelfState* self_module_state(void);
Module* self_module(void);

#endif
