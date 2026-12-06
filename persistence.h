#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include "working_memory.h"
#include "episodic_memory.h"
#include "counter_factual.h"

int wm_save(const WorkingMemory* wm, const char* filepath);
int wm_load(WorkingMemory* wm, const char* filepath);

int episodic_save(const EpisodicMemoryState* em, const char* filepath);
int episodic_load(EpisodicMemoryState* em, const char* filepath);

int counter_factual_save(const CounterFactualState* cs, const char* filepath);
int counter_factual_load(CounterFactualState* cs, const char* filepath);

#endif
