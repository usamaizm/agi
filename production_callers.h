#ifndef PRODUCTION_CALLERS_H
#define PRODUCTION_CALLERS_H

/*
 * production_callers — Lane AI: production callers for slices that
 * landed caller-less (knowledge_base, goal_record, rsi_loop,
 * platonic). Called from main.c one-shot commands:
 *   self          -> self_map/self_model built from live registry+bus
 *   goals         -> canonical goal records (goal_record migration)
 *   rsi status / rsi propose ... -> proposal-loop record keeping
 *   platonic check -> synthetic-anchor alignment self-check
 *
 * Honest limits: this wires callers, it does not deepen the slices.
 * The knowledge base is rebuilt per invocation from compiled-in
 * facts (no persistence, no world facts invented); RSI proposals
 * are recorded in-process only and promotion integrates no code;
 * the platonic check uses synthetic anchors, no external model
 * spaces; knowledge promotion stays undecided (PROPOSED only).
 */

#include "goal_record.h"
#include "knowledge_base.h"
#include "rsi_loop.h"

/* Build self_map (compiled modules present, tier unknown — the
 * keystone audit is not compiled in, so no tier is claimed) plus
 * infra nodes, and self_model capabilities at honest levels.
 * Returns 0, or -1 fail-closed. */
int production_callers_build_self_knowledge(KnowledgeBase* kb);

/* Testable core: explicit module names and adopted-node count. */
int production_callers_build_self_knowledge_from(
    KnowledgeBase* kb, const char* const* module_names, int module_count,
    int adopted_nodes);

/* Canonical goals from the live stores. Returns 0 or -1. */
int production_callers_canonical_goals(const Cognition* cognition,
                                       GoalRecordSet* out);

/* Process-lifetime RSI loop (record-keeping only). */
RsiLoop* production_callers_rsi_loop(void);

/* Synthetic rotated-anchor alignment check. On success writes
 * mean/min anchor cosine. Returns 0 or -1. */
int production_callers_platonic_selfcheck(double* mean_cosine,
                                          double* min_cosine);

#endif
