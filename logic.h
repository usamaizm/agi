#ifndef LOGIC_H
#define LOGIC_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_SYLLOGISMS 24
#define MAX_PREMISES 8
#define MAX_PREMISE_LEN 64
#define MAX_CONCLUSION_LEN 64
#define MAX_FALLACIES 16
#define MAX_FALLACY_LEN 64

typedef enum {
    LOGIC_VALID,
    LOGIC_INVALID,
    LOGIC_UNDETERMINED
} LogicValidity;

typedef struct {
    char premise[MAX_PREMISE_LEN];
    float truth_value;
    time_t asserted;
} Premise;

typedef struct {
    Premise premises[MAX_PREMISES];
    int premise_count;
    char conclusion[MAX_CONCLUSION_LEN];
    float confidence;
    LogicValidity validity;
    time_t formed;
} Syllogism;

typedef struct {
    char fallacy[MAX_FALLACY_LEN];
    int detected_count;
} Fallacy;

typedef struct {
    Premise premises[MAX_PREMISES];
    int premise_count;
    Syllogism syllogisms[MAX_SYLLOGISMS];
    int syllogism_count;
    Fallacy fallacies[MAX_FALLACIES];
    int fallacy_count;
    float logical_consistency; /* -1 = unreported */
    time_t last_reasoning;
} LogicState;

void logic_init(void* state);
void logic_run(void* state);
void logic_cleanup(void* state);

/* Appends exactly; a premise that does not fit whole, a
 * duplicate, or a truth value outside finite 0..1 rejects
 * instead of truncating or averaging into the recorded
 * premise. */
int logic_add_premise(LogicState* l, const char* premise, float truth);
/* Forms a syllogism from the recorded premises exactly:
 * confidence is their exact mean truth value and validity
 * stays LOGIC_UNDETERMINED — no proof is claimed. No
 * recorded premises, a conclusion that does not fit whole,
 * or a duplicate conclusion rejects. */
int logic_form_syllogism(LogicState* l, const char* conclusion);
/* Returns the recorded validity exactly; confidence
 * thresholds invent no validity, and an unknown index is
 * LOGIC_UNDETERMINED. */
LogicValidity logic_validate(LogicState* l, int syllogism_index);
/* Records a detection exactly; a fallacy that does not fit
 * whole rejects instead of truncating into a collision. */
int logic_detect_fallacy(LogicState* l, const char* fallacy);
/* Recorded consistency exactly; -1 on NULL or unreported. */
float logic_get_consistency(LogicState* l);
/* Refused: no inference engine exists, so no premise,
 * truth value, or conclusion is fabricated. Records
 * nothing and returns -1. */
int logic_infer(LogicState* l, const char* antecedent, const char* consequent);

/* Binary MSG_NOTIFY payload: one producer-reported premise
 * appended exactly, with consistency/reasoning totals
 * recorded exactly; nothing is premised, concluded,
 * validated, or inferred by message and syllogisms and
 * fallacies are untouched. An empty premise reports the
 * totals only, with a zero premise descriptor. truth_value
 * is finite 0..1, asserted >= 0 (0 = unreported),
 * consistency -1 (unreported) or finite 0..1,
 * last_reasoning >= 0. */
typedef struct {
    char premise[MAX_PREMISE_LEN]; /* zero-padded */
    float truth_value;             /* finite 0..1 */
    int64_t asserted;              /* >= 0 */
    float logical_consistency;     /* -1 or finite 0..1 */
    int64_t last_reasoning;        /* >= 0 */
} LogicReportMsg;

/* Real handler (dummy-handler tranche 37): MSG_NOTIFY
 * LogicReportMsg appends the producer-reported premise
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int logic_handle_message(const Message* msg);

LogicState* logic_module_state(void);
Module* logic_module(void);

#endif
