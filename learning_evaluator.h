#ifndef LEARNING_EVALUATOR_H
#define LEARNING_EVALUATOR_H
#include <stdbool.h>
#include <stddef.h>
#define LEARNING_EVAL_MAX 128
typedef struct { double baseline,candidate; } LearningPair;
typedef struct { LearningPair pairs[LEARNING_EVAL_MAX]; size_t count; double min_improvement; double max_regression; size_t min_samples; } LearningEvaluator;
typedef enum { LEARNING_HOLD=0, LEARNING_PROMOTE, LEARNING_REJECT } LearningDecision;
void learning_evaluator_init(LearningEvaluator *evaluator,size_t min_samples,double min_improvement);
bool learning_evaluator_set_max_regression(LearningEvaluator *evaluator,double tolerance);
bool learning_evaluator_add(LearningEvaluator *evaluator,double baseline,double candidate);
LearningDecision learning_evaluator_decide(const LearningEvaluator *evaluator,double *mean_delta);
#endif
