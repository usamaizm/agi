#ifndef PLAN_PERSISTENCE_H
#define PLAN_PERSISTENCE_H

#include "planning_executor.h"

/*
 * plan_persistence.h -- cross-process persistence for the planning
 * singleton and its offer-only executor.
 *
 * One-shot CLI invocations (`agi plan <word>`, `agi plan status`,
 * `agi plan cancel`) each run in a fresh process, so the in-memory
 * planning state and the outstanding offered step must survive the
 * process boundary exactly: same plans, same step, same offer token,
 * same queued task. Nothing is executed, advanced, or verified by
 * saving or loading; an outstanding offer is restored as outstanding,
 * still awaiting an independently verified outcome.
 *
 * Format v1: 19-byte header (magic "AGIPLN1", version, payload
 * length, FNV-1a checksum over the payload) followed by a fixed
 * field-by-field payload (planning counters, next offer token, every
 * plan slot, executor correlation fields, and the executor task
 * table). Saves are atomic (temp file + fsync + rename). Loads are
 * strict: the whole file is validated (magic, version, exact length,
 * checksum, field ranges, and cross-field consistency between the
 * outstanding offer, its plan, and its queued task) and decoded into
 * a candidate before live state is replaced, so a corrupt or
 * inconsistent file returns -1 and leaves live state untouched.
 * A missing file is not corruption: plan_persistence_load returns 1
 * and leaves live state untouched, so first use starts empty.
 */

#define PLAN_PERSISTENCE_VERSION 1
#define PLAN_PERSISTENCE_MAGIC "AGIPLN1"
#define PLAN_PERSISTENCE_DEFAULT_PATH "agi_plan.dat"

/* Returns 0 on success, -1 on failure (live state unchanged). */
int plan_persistence_save(const PlanningExecutor *executor,
                          const char *path);

/* Returns 0 when state was restored, 1 when no file exists (live
 * state untouched), -1 on corrupt/invalid file (live state
 * untouched). Restores the planning singleton and *executor. */
int plan_persistence_load(PlanningExecutor *executor, const char *path);

#endif
