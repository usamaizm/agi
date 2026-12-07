#include "learning_evaluator.h"
#include <math.h>
#include <string.h>
void learning_evaluator_init(LearningEvaluator*e,size_t n,double improvement){if(!e)return;memset(e,0,sizeof(*e));e->min_samples=n?n:1;e->min_improvement=isfinite(improvement)?improvement:0.0;}
bool learning_evaluator_add(LearningEvaluator*e,double b,double c){if(!e||e->count==LEARNING_EVAL_MAX||!isfinite(b)||!isfinite(c))return false;e->pairs[e->count++]=(LearningPair){b,c};return true;}
LearningDecision learning_evaluator_decide(const LearningEvaluator*e,double*out){if(out)*out=0;if(!e||e->count<e->min_samples||!e->count)return LEARNING_HOLD;double sum=0;for(size_t i=0;i<e->count;i++)sum+=e->pairs[i].candidate-e->pairs[i].baseline;double mean=sum/(double)e->count;if(out)*out=mean;if(mean>=e->min_improvement)return LEARNING_PROMOTE;return LEARNING_REJECT;}