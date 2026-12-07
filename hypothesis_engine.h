#ifndef HYPOTHESIS_ENGINE_H
#define HYPOTHESIS_ENGINE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define HYPOTHESIS_MAX 48
#define HYPOTHESIS_EVIDENCE_MAX 12
#define HYPOTHESIS_TEXT 112
typedef enum { HYPOTHESIS_OPEN=0, HYPOTHESIS_SUPPORTED, HYPOTHESIS_REFUTED, HYPOTHESIS_MIXED } HypothesisStatus;
typedef enum { EVIDENCE_SUPPORTS=1, EVIDENCE_REFUTES=2 } EvidencePolarity;
typedef struct { char source[HYPOTHESIS_TEXT]; EvidencePolarity polarity; double weight; } HypothesisEvidence;
typedef struct { uint32_t id; char statement[HYPOTHESIS_TEXT]; HypothesisEvidence evidence[HYPOTHESIS_EVIDENCE_MAX]; size_t evidence_count; HypothesisStatus status; double support_weight,refute_weight; } Hypothesis;
typedef struct { Hypothesis items[HYPOTHESIS_MAX]; size_t count; uint64_t rejected; } HypothesisEngine;
void hypothesis_engine_init(HypothesisEngine *engine);
uint32_t hypothesis_add(HypothesisEngine *engine,const char *statement);
bool hypothesis_add_evidence(HypothesisEngine *engine,uint32_t id,EvidencePolarity polarity,double weight,const char *source);
const Hypothesis *hypothesis_get(const HypothesisEngine *engine,uint32_t id);
#endif
