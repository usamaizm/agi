#ifndef LOGIC_H
#define LOGIC_H

#include "module.h"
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
    float logical_consistency;
    time_t last_reasoning;
} LogicState;

void logic_init(void* state);
void logic_run(void* state);
void logic_cleanup(void* state);

int logic_add_premise(LogicState* l, const char* premise, float truth);
int logic_form_syllogism(LogicState* l, const char* conclusion);
LogicValidity logic_validate(LogicState* l, int syllogism_index);
int logic_detect_fallacy(LogicState* l, const char* fallacy);
float logic_get_consistency(LogicState* l);
int logic_infer(LogicState* l, const char* antecedent, const char* consequent);

LogicState* logic_module_state(void);
Module* logic_module(void);

#endif
