#ifndef RSI_CYCLE_CLI_H
#define RSI_CYCLE_CLI_H
/* One-shot production caller for the RSI closed loop.
 * Runs exactly one bounded synthetic cycle in-process: a demo
 * slot change through sandbox checks, held-out scoring with
 * counted abstention, promotion only on evaluated pass, apply,
 * regression probe, exact rollback on regression.
 * Honest limits: scores are synthetic machinery checks, the slot
 * is in-memory and lost at exit, no shipped source/binary is
 * modified, nothing is persisted, knowledge promotion untouched.
 */
#include "rsi_closed_loop.h"
typedef struct {
    int ran;            /* cycle executed (not unavailable) */
    int kept;           /* promoted, applied, kept in-process */
    int64_t slot_before;
    int64_t slot_after;
    RsiClosedResult result;
} RsiCycleCliReport;
/* 1 kept, 0 completed-not-kept/unavailable, -1 invalid. */
int rsi_cycle_cli_run(RsiCycleCliReport* report);
#endif
