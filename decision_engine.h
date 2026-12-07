#ifndef DECISION_ENGINE_H
#define DECISION_ENGINE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define DECISION_MAX_CANDIDATES 16
#define DECISION_MAX_CRITERIA 12
#define DECISION_TEXT 80
typedef struct { char name[DECISION_TEXT]; double weight; } DecisionCriterion;
typedef struct { uint32_t id; char name[DECISION_TEXT]; double values[DECISION_MAX_CRITERIA]; bool supplied[DECISION_MAX_CRITERIA]; } DecisionCandidate;
typedef struct { DecisionCriterion criteria[DECISION_MAX_CRITERIA]; size_t criterion_count; DecisionCandidate candidates[DECISION_MAX_CANDIDATES]; size_t candidate_count; } DecisionProblem;
typedef struct { uint32_t candidate_id; double score; size_t scored_criteria; } DecisionResult;
void decision_problem_init(DecisionProblem *problem);
int decision_add_criterion(DecisionProblem *problem,const char *name,double weight);
uint32_t decision_add_candidate(DecisionProblem *problem,const char *name);
bool decision_set_value(DecisionProblem *problem,uint32_t candidate_id,size_t criterion,double value);
bool decision_score(const DecisionProblem *problem,DecisionResult *results,size_t capacity,size_t *count);
bool decision_recommend(const DecisionProblem *problem,DecisionResult *best);
#endif
